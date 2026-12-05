#include "layout.h"

struct Point stop_point(const struct IntersectionBox *box, enum ApproachId id, int lane)
{
    switch (id) {
        case NORTH: return (struct Point){ box->left + LANE_COLS * lane + LANE_MID_OFFSET, box->top - STOP_LINE_GAP };
        case SOUTH: return (struct Point){ box->right - LANE_COLS * lane - LANE_MID_OFFSET, box->bottom + STOP_LINE_GAP };
        case WEST:  return (struct Point){ box->left - STOP_LINE_GAP, box->bottom - ARM_EDGE_GAP - LANE_ROWS * lane };
        case EAST:  return (struct Point){ box->right + STOP_LINE_GAP, box->top + ARM_EDGE_GAP + LANE_ROWS * lane };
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
        case SOUTH: return (struct Point){ box->left + LANE_COLS * lane + LANE_MID_OFFSET, box->bottom + ARM_ROWS - ARM_EDGE_GAP };
        case NORTH: return (struct Point){ box->right - LANE_COLS * lane - LANE_MID_OFFSET, box->top - ARM_ROWS + ARM_EDGE_GAP };
        case EAST:  return (struct Point){ box->right + ARM_COLS - ARM_EDGE_GAP, box->bottom - ARM_EDGE_GAP - LANE_ROWS * lane };
        case WEST:  return (struct Point){ box->left - ARM_COLS + ARM_EDGE_GAP, box->top + ARM_EDGE_GAP + LANE_ROWS * lane };
    }
    return (struct Point){0, 0};
}

bool road_contains(const struct IntersectionBox *box, struct Point point)
{
    int arm_top = box->top - ARM_ROWS;
    int arm_bottom = box->bottom + ARM_ROWS;
    int arm_left = box->left - ARM_COLS;
    int arm_right = box->right + ARM_COLS;

    bool in_vertical_arm = point.x > box->left && point.x < box->right && point.y > arm_top && point.y < arm_bottom;
    bool in_horizontal_arm = point.y > box->top && point.y < box->bottom && point.x > arm_left && point.x < arm_right;

    return in_vertical_arm || in_horizontal_arm;
}

bool intersection_contains(const struct IntersectionBox *box, struct Point point)
{
    return point.x >= box->left && point.x <= box->right && point.y >= box->top && point.y <= box->bottom;
}