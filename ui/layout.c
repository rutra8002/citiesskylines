#include "layout.h"

struct Point stop_point(const struct IntersectionBox *box, enum ApproachId id, int lane)
{
    switch (id) {
        case NORTH: return (struct Point){ box->left + LANE_COLS * lane + LANE_COLS / 2, box->top - 1 };
        case SOUTH: return (struct Point){ box->right - LANE_COLS * lane - LANE_COLS / 2, box->bottom + 1 };
        case WEST:  return (struct Point){ box->left - CAR_STEP_COLS + 1, box->bottom - 1 - LANE_ROWS * lane };
        case EAST:  return (struct Point){ box->right + CAR_STEP_COLS - 1, box->top + 1 + LANE_ROWS * lane };
    }
    return (struct Point){0, 0};
}

struct Point queue_step(enum ApproachId id)
{
    switch (id) {
        case NORTH: return (struct Point){ 0, -1 };
        case SOUTH: return (struct Point){ 0, 1 };
        case WEST:  return (struct Point){ -CAR_STEP_COLS, 0 };
        case EAST:  return (struct Point){ CAR_STEP_COLS, 0 };
    }
    return (struct Point){0, 0};
}

struct Point exit_point(const struct IntersectionBox *box, enum ApproachId to, int lane)
{
    switch (to) {
        case SOUTH: return (struct Point){ box->left + LANE_COLS * lane + LANE_COLS / 2, box->bottom + ARM_ROWS - 1 };
        case NORTH: return (struct Point){ box->right - LANE_COLS * lane - LANE_COLS / 2, box->top - ARM_ROWS + 1 };
        case EAST:  return (struct Point){ box->right + ARM_COLS - 1, box->bottom - 1 - LANE_ROWS * lane };
        case WEST:  return (struct Point){ box->left - ARM_COLS + 1, box->top + 1 + LANE_ROWS * lane };
    }
    return (struct Point){0, 0};
}