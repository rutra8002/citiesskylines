#include "animation.h"
#include "path.h"

static enum ApproachId opposite(enum ApproachId id)
{
    switch (id) {
        case NORTH: return SOUTH;
        case SOUTH: return NORTH;
        case EAST:  return WEST;
        case WEST:  return EAST;
    }
    return id;
}

enum ApproachId animation_destination(enum ApproachId from, enum Maneuver maneuver)
{
    switch (from) {
        case NORTH:
            if (maneuver == MANEUVER_LEFT) return EAST;
            if (maneuver == MANEUVER_RIGHT) return WEST;
            return SOUTH;
        case SOUTH:
            if (maneuver == MANEUVER_LEFT) return WEST;
            if (maneuver == MANEUVER_RIGHT) return EAST;
            return NORTH;
        case EAST:
            if (maneuver == MANEUVER_LEFT) return SOUTH;
            if (maneuver == MANEUVER_RIGHT) return NORTH;
            return WEST;
        case WEST:
            if (maneuver == MANEUVER_LEFT) return NORTH;
            if (maneuver == MANEUVER_RIGHT) return SOUTH;
            return EAST;
    }
    return opposite(from);
}

char vehicle_arrow(enum ApproachId from, enum Maneuver maneuver)
{
    switch (animation_destination(from, maneuver)) {
        case NORTH: return '^';
        case SOUTH: return 'v';
        case EAST:  return '>';
        case WEST:  return '<';
    }
    return '?';
}

// traffic leaving toward `to` drives on the half of the road used by the opposite approach
static int destination_lane(const struct Intersection *intersection, enum ApproachId to, int lane)
{
    int lanes = intersection->approaches[opposite(to)].lane_count;

    if (lane >= lanes) {
        lane = lanes - 1;
    }
    return lane;
}

// all points are offsets from the box edges, so a box at (0, 0) gives the same distances
static struct IntersectionBox virtual_box(const struct Intersection *intersection)
{
    return (struct IntersectionBox){
        .left = 0,
        .top = 0,
        .right = LANE_COLS * (intersection->approaches[NORTH].lane_count + intersection->approaches[SOUTH].lane_count),
        .bottom = LANE_ROWS * (intersection->approaches[EAST].lane_count + intersection->approaches[WEST].lane_count),
    };
}

static int path_duration(const struct Intersection *intersection, enum ApproachId from, int from_lane, enum ApproachId to, int to_lane)
{
    struct IntersectionBox box = virtual_box(intersection);
    struct Path path;

    path_build(&path, &box, from, from_lane, to, to_lane);
    return path_length(&path);
}

static void build_moving_path(struct Path *path, const struct IntersectionBox *box, const struct MovingVehicle *moving)
{
    enum ApproachId to = animation_destination(moving->from, moving->vehicle.maneuver);

    path_build(path, box, moving->from, moving->lane, to, moving->to_lane);
}

struct Point animation_position(const struct IntersectionBox *box, const struct MovingVehicle *moving, int progress)
{
    struct Path path;

    build_moving_path(&path, box, moving);
    return path_position(&path, progress);
}

// the approach a car would come from if it were on the right of `id`
static enum ApproachId right_of(enum ApproachId id)
{
    switch (id) {
        case NORTH: return WEST;
        case WEST:  return SOUTH;
        case SOUTH: return EAST;
        case EAST:  return NORTH;
    }
    return id;
}

// true when `a` should move before `b` when both want the same cell
static bool comes_first(const struct MovingVehicle *a, const struct MovingVehicle *b)
{
    bool a_inside = a->progress > 0;
    bool b_inside = b->progress > 0;

    // a car that already entered the intersection never yields to a car still outside
    if (a_inside != b_inside) {
        return a_inside;
    }

    if (a_inside) {
        // both are inside: the car that entered first keeps going
        if (a->progress != b->progress) {
            return a->progress > b->progress;
        }
        return a->vehicle.id < b->vehicle.id;
    }

    // both are still outside: decide who gets to enter first
    if (a->from == b->from) {
        // same approach, only the vehicle id can decide
    } else if (a->from == opposite(b->from)) {
        // opposite approaches: a left turn crosses the oncoming car, so it yields
        bool a_left = a->vehicle.maneuver == MANEUVER_LEFT;
        bool b_left = b->vehicle.maneuver == MANEUVER_LEFT;

        if (a_left != b_left) {
            return !a_left;
        }
    } else {
        // perpendicular approaches: the car on the right goes first
        if (b->from == right_of(a->from)) {
            return false;
        }
        if (a->from == right_of(b->from)) {
            return true;
        }
    }

    if (a->progress != b->progress) {
        return a->progress > b->progress;
    }
    return a->vehicle.id < b->vehicle.id;
}

void animation_reset(struct Animation *animation)
{
    *animation = (struct Animation){0};
}

static void start_moving(struct Animation *animation, const struct Intersection *intersection, const struct Released *released)
{
    if (animation->count >= MAX_MOVING) {
        return;
    }

    enum Maneuver maneuver = released->vehicle.maneuver;
    enum ApproachId to = animation_destination(released->approach, maneuver);
    int to_lane = destination_lane(intersection, to, released->lane);
    int progress = 0;

    // if the stop line is still busy, queue this car behind the cars already waiting there
    for (int i = 0; i < animation->count; i++) {
        const struct MovingVehicle *waiting = &animation->moving[i];

        if (waiting->from == released->approach && waiting->lane == released->lane && waiting->progress <= progress) {
            progress = waiting->progress - 1;
        }
    }

    animation->moving[animation->count++] = (struct MovingVehicle){
        .vehicle = released->vehicle,
        .from = released->approach,
        .lane = released->lane,
        .to_lane = to_lane,
        .progress = progress,
        .duration = path_duration(intersection, released->approach, released->lane, to, to_lane),
    };
}

static bool cell_occupied(const struct Point *positions, const bool *alive, int count, int self, struct Point cell)
{
    for (int j = 0; j < count; j++) {
        if (j != self && alive[j] && positions[j].x == cell.x && positions[j].y == cell.y) {
            return true;
        }
    }
    return false;
}

static void advance_moving(struct Animation *animation, const struct Intersection *intersection)
{
    struct IntersectionBox box = virtual_box(intersection);
    struct MovingVehicle *cars = animation->moving;
    int count = animation->count;
    struct Point positions[MAX_MOVING];
    bool alive[MAX_MOVING];
    int order[MAX_MOVING];

    for (int i = 0; i < count; i++) {
        positions[i] = animation_position(&box, &cars[i], cars[i].progress);
        alive[i] = cars[i].progress < cars[i].duration;  // arrived cars leave on the next step
        order[i] = i;
    }

    // cars further into the intersection move first, ties are broken by the right-hand rule
    for (int i = 1; i < count; i++) {
        int index = order[i];
        int j = i - 1;

        while (j >= 0 && comes_first(&cars[index], &cars[order[j]])) {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = index;
    }

    for (int k = 0; k < count; k++) {
        int i = order[k];

        if (!alive[i]) {
            continue;
        }

        struct Path path;
        build_moving_path(&path, &box, &cars[i]);
        int next_progress = cars[i].progress + 1;
        struct Point target = path_position(&path, next_progress);

        if (cell_occupied(positions, alive, count, i, target)) {
            continue;
        }

        cars[i].progress = next_progress;
        positions[i] = target;
    }

    int kept = 0;

    for (int i = 0; i < count; i++) {
        if (alive[i]) {
            cars[kept++] = cars[i];
        }
    }
    animation->count = kept;
}

void animation_update(struct Animation *animation, const struct Intersection *intersection)
{
    for (int i = 0; i < intersection->released_count; i++) {
        start_moving(animation, intersection, &intersection->released[i]);
    }
    advance_moving(animation, intersection);
}