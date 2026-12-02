#include "animation.h"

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
    switch (maneuver) {
    case MANEUVER_STRAIGHT: return opposite(from);
    }
    return from;
}

static int travel_steps(const struct Intersection *intersection, const struct MovingVehicle *moving)
{
    const struct Approach *approaches = intersection->approaches;
    int crossed_lanes;

    if (moving->from == NORTH || moving->from == SOUTH) {
        crossed_lanes = approaches[EAST].lane_count + approaches[WEST].lane_count;
    } else {
        crossed_lanes = approaches[NORTH].lane_count + approaches[SOUTH].lane_count;
    }

    return LANE_ROWS * crossed_lanes + ARM_ROWS;
}

void animation_reset(struct Animation *animation)
{
    *animation = (struct Animation){0};
}

static void start_moving(struct Animation *animation, const struct Released *released)
{
    if (animation->count >= MAX_MOVING) {
        return;
    }

    animation->moving[animation->count++] = (struct MovingVehicle){
        .vehicle = released->vehicle,
        .from = released->approach,
        .lane = released->lane,
        .maneuver = MANEUVER_STRAIGHT,
        .progress = 0,
    };
}

static void advance_moving(struct Animation *animation, const struct Intersection *intersection)
{
    int kept = 0;

    for (int i = 0; i < animation->count; i++) {
        struct MovingVehicle *moving = &animation->moving[i];

        moving->progress++;
        if (moving->progress <= travel_steps(intersection, moving)) {
            animation->moving[kept++] = *moving;
        }
    }
    animation->count = kept;
}

void animation_update(struct Animation *animation, const struct Intersection *intersection)
{
    for (int i = 0; i < intersection->released_count; i++) {
        start_moving(animation, &intersection->released[i]);
    }
    advance_moving(animation, intersection);
}