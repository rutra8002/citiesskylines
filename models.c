#include "models.h"

#include <stdlib.h>
#include <string.h>

const char *const approach_names[4] = { "north", "south", "east", "west" };

enum Maneuver random_maneuver()
{
    static const enum Maneuver maneuvers[] = { MANEUVER_LEFT, MANEUVER_STRAIGHT, MANEUVER_RIGHT };

    return maneuvers[rand() % 3];
}

int approach_from_name(const char *name)
{
    for (int i = 0; i < 4; i++) {
        if (strcmp(name, approach_names[i]) == 0) {
            return i;
        }
    }
    return -1;
}

int is_blank(const char *line)
{
    return line[strspn(line, " \t\r\n")] == '\0';
}
