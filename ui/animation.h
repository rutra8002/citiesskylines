#pragma once

#include "layout.h"
#include "../models.h"

#define PATH_MARGIN_STEPS 2  // spare cells beyond the end of a path
// worst-case number of animation steps needed to cross the junction
#define MAX_TRAVEL_STEPS (LANE_COLS * OPPOSITE_APPROACHES * MAX_LANES + ARM_COLS + LANE_ROWS * OPPOSITE_APPROACHES * MAX_LANES + ARM_ROWS + PATH_MARGIN_STEPS)
#define MAX_MOVING (APPROACH_COUNT * MAX_LANES * MAX_TRAVEL_STEPS) // maximum number of cars animating at once
#define MOVE_STEP 1          // path points advanced per animation update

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

// admits one queued car into the junction; false means its entry cells are occupied
bool animation_admit(struct Animation *animation, const struct Intersection *intersection,
                     enum ApproachId from, int lane, struct Vehicle vehicle);

void animation_update(struct Animation *animation, const struct Intersection *intersection);

enum ApproachId animation_destination(enum ApproachId from, enum Maneuver maneuver);

char vehicle_arrow(enum ApproachId from, enum Maneuver maneuver);

struct Point animation_position(const struct IntersectionBox *box, const struct MovingVehicle *moving, int progress);