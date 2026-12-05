#pragma once

#include "../models.h"

#define CELL_ASPECT 2
#define LANE_ROWS 2
#define LANE_COLS (LANE_ROWS * CELL_ASPECT)
#define ARM_ROWS 10
#define ARM_COLS (ARM_ROWS * CELL_ASPECT)
#define CAR_STEP_COLS 1

#define OPPOSITE_APPROACHES (APPROACH_COUNT / 2)
#define LANE_MID_OFFSET (LANE_COLS / 2)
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