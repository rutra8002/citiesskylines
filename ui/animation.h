#pragma once

#include "layout.h"
#include "../models.h"

#define MAX_TRAVEL_STEPS (LANE_COLS * 2 * MAX_LANES + ARM_COLS + LANE_ROWS * 2 * MAX_LANES + ARM_ROWS + 2)
#define MAX_MOVING (4 * MAX_LANES * MAX_TRAVEL_STEPS)

struct MovingVehicle {
    struct Vehicle vehicle;
    enum ApproachId from;
    int lane;               // lane it came from
    int to_lane;            // lane it drives into
    int progress;           // steps made since the stop line
    int duration;           // steps needed to drive the whole path
};

struct Animation {
    struct MovingVehicle moving[MAX_MOVING];
    int count;
};

void animation_reset(struct Animation *animation);

void animation_update(struct Animation *animation, const struct Intersection *intersection);

enum ApproachId animation_destination(enum ApproachId from, enum Maneuver maneuver);

char vehicle_arrow(enum ApproachId from, enum Maneuver maneuver);

struct Point animation_position(const struct IntersectionBox *box, const struct MovingVehicle *moving, int progress);