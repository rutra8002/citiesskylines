#include "models.h"

#include <string.h>

const char *const approach_names[4] = { "north", "south", "east", "west" };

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

static enum ApproachId opposite(enum ApproachId id)
{
    switch (id) {
        case NORTH: return SOUTH;
        case SOUTH: return NORTH;
        case EAST:  return WEST;
        case WEST:  return EAST;
    }
    return id;
}

enum ApproachId approach_destination(enum ApproachId from, enum Maneuver maneuver)
{
    switch (maneuver) {
        case MANEUVER_STRAIGHT: return opposite(from);
    }
    return from;
}