#include "animation_render.h"

#include <curses.h>
#include <stdlib.h>

#include "../render.h"

#define MAX_PATH_POINTS 3  // start, turn corner, end

struct Path {
    struct Point points[MAX_PATH_POINTS];
    int count;
};

static struct Path build_path(const struct IntersectionBox *box, enum ApproachId from, int lane, enum Maneuver maneuver)
{
    enum ApproachId to = animation_destination(from, maneuver);
    struct Path path = {0};

    path.points[path.count++] = stop_point(box, from, lane);
    path.points[path.count++] = exit_point(box, to, lane);
    return path;
}

static int segment_length(struct Point a, struct Point b)
{
    return abs(b.y - a.y) * CELL_ASPECT + abs(b.x - a.x);
}

static struct Point path_position(const struct Path *path, int steps)
{
    int distance = steps * CELL_ASPECT;

    for (int i = 1; i < path->count; i++) {
        struct Point a = path->points[i - 1];
        struct Point b = path->points[i];
        int segment = segment_length(a, b);

        if (segment > 0 && distance <= segment) {
            return (struct Point){ a.x + (b.x - a.x) * distance / segment,
                                   a.y + (b.y - a.y) * distance / segment };
        }
        distance -= segment;
    }
    return path->points[path->count - 1];
}

void animation_draw(const struct IntersectionBox *box, const struct Animation *animation)
{
    for (int i = 0; i < animation->count; i++) {
        const struct MovingVehicle *moving = &animation->moving[i];
        struct Path path = build_path(box, moving->from, moving->lane, moving->maneuver);
        struct Point position = path_position(&path, moving->progress);
        chtype symbol;

        if (moving->vehicle.privileged) {
            symbol = '!' | A_BOLD;
        } else {
            symbol = ACS_DIAMOND;
        }

        mvaddch(position.y, position.x, symbol | COLOR_PAIR(PAIR_GREEN));
    }
}