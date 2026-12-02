#pragma once

#include "layout.h"
#include "../models.h"

#define MAX_TRAVEL_STEPS (LANE_ROWS * 2 * MAX_LANES + ARM_ROWS + 1)
#define MAX_MOVING (4 * MAX_LANES * MAX_TRAVEL_STEPS)

enum Maneuver { MANEUVER_STRAIGHT };

struct MovingVehicle {
    struct Vehicle vehicle;
    enum ApproachId from;
    int lane;
    enum Maneuver maneuver;
    int progress;           // steps made since the stop line
};

struct Animation {
    struct MovingVehicle moving[MAX_MOVING];
    int count;
};

void animation_reset(struct Animation *animation);

void animation_update(struct Animation *animation, const struct Intersection *intersection);

enum ApproachId animation_destination(enum ApproachId from, enum Maneuver maneuver);