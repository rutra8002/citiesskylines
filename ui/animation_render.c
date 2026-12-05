#include "animation_render.h"

#include <curses.h>

#include "../render.h"

static bool on_exit_arm(const struct IntersectionBox *box, struct Point point, enum ApproachId to)
{
    switch (to) {
        case NORTH: return point.y < box->top;
        case SOUTH: return point.y > box->bottom;
        case EAST:  return point.x > box->right;
        case WEST:  return point.x < box->left;
    }
    return false;
}

void animation_draw(const struct IntersectionBox *box, const struct Animation *animation, const struct Intersection *intersection)
{
    for (int i = 0; i < animation->count; i++) {
        const struct MovingVehicle *moving = &animation->moving[i];
        struct Point position = animation_position(box, moving, moving->progress);
        chtype symbol;
        short color;

        if (!road_contains(box, position)) {
            continue;
        }

        symbol = (chtype)vehicle_arrow(moving->from, moving->vehicle.maneuver);
        if (moving->vehicle.privileged) {
            symbol |= A_BOLD;
        }

        enum ApproachId to = animation_destination(moving->from, moving->vehicle.maneuver);

        // once a car has crossed, its light no longer concerns it - stay green on the way out
        if (intersection_contains(box, position) || on_exit_arm(box, position, to) ||
            intersection->approaches[moving->from].light == GREEN) {
            color = PAIR_GREEN;
        } else {
            color = PAIR_RED;
        }

        mvaddch(position.y, position.x, symbol | (moving->vehicle.privileged ? EMERGENCY_ATTR : COLOR_PAIR(color)));
    }
}