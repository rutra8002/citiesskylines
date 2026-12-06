#pragma once

#include "layout.h"

#define MAX_PATH_POINTS 3  // start, turn corner, end
#define PATH_START_INDEX 0   // index of the stop-line point
#define PATH_CORNER_INDEX 1  // index of the turn corner
#define PATH_END_INDEX 2     // index of the exit point

struct Path {
    struct Point points[MAX_PATH_POINTS];
    int count;
};

// the route from one approach lane to another approach lane
void path_build(struct Path *path, const struct IntersectionBox *box, enum ApproachId from, int from_lane, enum ApproachId to, int to_lane);

int path_length(const struct Path *path);

// point after travelling distance cells along the path
struct Point path_position(const struct Path *path, int distance);
