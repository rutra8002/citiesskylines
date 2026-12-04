#include "animation_render.h"

#include <curses.h>

#include "../render.h"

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

        if (intersection_contains(box, position)) {
            color = PAIR_GREEN;  // cars inside the junction are always green
        } else if (intersection->approaches[moving->from].light == GREEN) {
            color = PAIR_GREEN;
        } else {
            color = PAIR_RED;
        }

        mvaddch(position.y, position.x, symbol | COLOR_PAIR(color));
    }
}