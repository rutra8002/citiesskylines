#pragma once

#include "../models.h"

#define CELL_ASPECT 2        // terminal columns per row: a map cell is twice as wide as tall
#define LANE_ROWS 2          // terminal rows per lane
#define LANE_COLS (LANE_ROWS * CELL_ASPECT)  // terminal columns per lane
#define ARM_ROWS 10          // terminal rows per approach arm
#define ARM_COLS (ARM_ROWS * CELL_ASPECT)    // terminal columns per approach arm
#define CAR_STEP_COLS 1      // terminal columns a car moves per animation step

#define OPPOSITE_APPROACHES (APPROACH_COUNT / 2)  // approaches served by one phase
#define LANE_MID_OFFSET (LANE_COLS / 2)           // centre column inside a lane
#define STOP_LINE_GAP 1    // stop line sits just outside the junction
#define ARM_EDGE_GAP 1     // far end of an arm is one cell inside its wall

struct IntersectionBox {
    int left, right, top, bottom;
};

struct Point {
    int x, y;
};

struct Point stop_point(const struct IntersectionBox *box, enum ApproachId id, int lane);

struct Point queue_step(enum ApproachId id);

struct Point exit_point(const struct IntersectionBox *box, enum ApproachId to, int lane);

bool road_contains(const struct IntersectionBox *box, struct Point point);

bool intersection_contains(const struct IntersectionBox *box, struct Point point);