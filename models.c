#include "models.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

const char *const approach_names[APPROACH_COUNT] = { "north", "south", "east", "west" };

enum Maneuver random_maneuver()
{
    static const enum Maneuver maneuvers[MANEUVER_COUNT] = { MANEUVER_LEFT, MANEUVER_STRAIGHT, MANEUVER_RIGHT };

    return maneuvers[rand() % MANEUVER_COUNT];
}

int approach_from_name(const char* name)
{
    for (int i = 0; i < APPROACH_COUNT; i++) {
        if (strcmp(name, approach_names[i]) == 0) {
            return i;
        }
    }
    return -1;
}

bool is_blank(const char* line)
{
    while (*line != '\0') {
        if (!isspace((unsigned char)*line)) { //unsigned, poniewaz dzialanie dla ujemnych charow jest niezdefiniowane
            return false;
        }
        line++;
    }
    return true;
}
