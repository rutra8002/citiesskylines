#pragma once

#include "layout.h"
#include "../models.h"

#define PATH_MARGIN_STEPS 2  // spare cells for a car queued behind the stop line
#define MAX_TRAVEL_STEPS (LANE_COLS * OPPOSITE_APPROACHES * MAX_LANES + ARM_COLS + \
                          LANE_ROWS * OPPOSITE_APPROACHES * MAX_LANES + ARM_ROWS + \
                          PATH_MARGIN_STEPS)
#define MAX_MOVING (APPROACH_COUNT * MAX_LANES * MAX_TRAVEL_STEPS)
#define MOVE_STEP 1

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