#include "path.h"

#include <stdlib.h>

static int segment_length(struct Point a, struct Point b)
{
    return abs(b.y - a.y) + abs(b.x - a.x);
}

void path_build(struct Path *path, const struct IntersectionBox *box, enum ApproachId from, int from_lane, enum ApproachId to, int to_lane)
{
    struct Point start = stop_point(box, from, from_lane);
    struct Point end = exit_point(box, to, to_lane);
    struct Point corner;

    if (from == NORTH || from == SOUTH) {
        corner = (struct Point){ start.x, end.y };
    } else {
        corner = (struct Point){ end.x, start.y };
    }

    path->points[PATH_START_INDEX] = start;
    path->points[PATH_CORNER_INDEX] = corner;
    path->points[PATH_END_INDEX] = end;
    path->count = MAX_PATH_POINTS;
}

int path_length(const struct Path *path)
{
    int total = 0;

    for (int i = PATH_CORNER_INDEX; i < path->count; i++) {
        total += segment_length(path->points[i - 1], path->points[i]);
    }
    return total;
}

struct Point path_position(const struct Path *path, int distance)
{
    for (int i = PATH_CORNER_INDEX; i < path->count; i++) {
        struct Point a = path->points[i - 1];
        struct Point b = path->points[i];
        int segment = segment_length(a, b);

        if (segment > 0 && distance <= segment) {
            return (struct Point){ a.x + (b.x - a.x) * distance / segment,a.y + (b.y - a.y) * distance / segment };
        }
        distance -= segment;
    }
    return path->points[PATH_END_INDEX];
}
