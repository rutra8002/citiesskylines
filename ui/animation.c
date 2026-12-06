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

void animation_reset(struct Animation *animation)
{
    *animation = (struct Animation){0};
}

static bool same_point(struct Point a, struct Point b)
{
    return a.x == b.x && a.y == b.y;
}

// a cell is taken if a car sits there or will move there on the next tick
static bool cell_taken(const struct Animation *animation, const struct IntersectionBox *box, struct Point cell)
{
    for (int i = 0; i < animation->count; i++) {
        const struct MovingVehicle *car = &animation->moving[i];

        if (same_point(animation_position(box, car, car->progress), cell) || same_point(animation_position(box, car, car->progress + MOVE_STEP), cell)) {
            return true;
        }
    }
    return false;
}

bool animation_admit(struct Animation *animation, const struct Intersection *intersection, enum ApproachId from, int lane, struct Vehicle vehicle)
{
    if (animation->count >= MAX_MOVING) {
        return false;
    }

    enum ApproachId to = animation_destination(from, vehicle.maneuver);
    int to_lane = destination_lane(intersection, to, lane);
    struct IntersectionBox box = virtual_box(intersection);
    struct Path path;

    path_build(&path, &box, from, lane, to, to_lane);

    struct Point start = path_position(&path, 0);
    struct Point first = path_position(&path, MOVE_STEP);

    if (cell_taken(animation, &box, start) || cell_taken(animation, &box, first)) {
        return false;
    }

    animation->moving[animation->count++] = (struct MovingVehicle){
        .vehicle = vehicle,
        .from = from,
        .lane = lane,
        .to_lane = to_lane,
        .progress = 0,
        .duration = path_length(&path),
    };
    return true;
}

// auto stoi na swoim miejscu dopuki nastepny point nie bedzie wolny/pusty
static bool cell_occupied(const struct Animation *animation, const struct IntersectionBox *box, int self, struct Point cell)
{
    for (int j = 0; j < animation->count; j++) {
        const struct MovingVehicle *other = &animation->moving[j];

        if (j != self && same_point(animation_position(box, other, other->progress), cell)) {
            return true;
        }
    }
    return false;
}

// auta, które dojechały do końca drogi znikają z animacji
static void remove_arrived(struct Animation *animation)
{
    int kept = 0;

    for (int i = 0; i < animation->count; i++) {
        if (animation->moving[i].progress < animation->moving[i].duration) {
            animation->moving[kept++] = animation->moving[i];
        }
    }
    animation->count = kept;
}

static void advance_moving(struct Animation *animation, const struct Intersection *intersection)
{
    struct IntersectionBox box = virtual_box(intersection);

    remove_arrived(animation);

    // tablica jest w kolejności wjazdu, więc auto z przodu rusza przed tym, które jedzie za nim
    for (int i = 0; i < animation->count; i++) {
        struct MovingVehicle *car = &animation->moving[i];
        int next_progress = car->progress + MOVE_STEP;
        struct Point target = animation_position(&box, car, next_progress);

        if (!cell_occupied(animation, &box, i, target)) {
            car->progress = next_progress;
        }
    }
}

void animation_update(struct Animation *animation, const struct Intersection *intersection)
{
    advance_moving(animation, intersection);
}