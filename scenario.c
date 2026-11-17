
#include "scenario.h"
#include "lane.h"
#include "simulation.h"
#include "render.h"

#include <stdio.h>
#include <string.h>

#define BUFFER_SIZE 100

void scenario_load(const char *path, struct Intersection *intersection)
{
    FILE *file = fopen(path, "r");

    char line[BUFFER_SIZE];

    int value;
    int next_id = 1;
    int current_direction = -1;

    if (file == NULL) {
        printf("Cannot open scenario file.\n");
        return;
    }

    while (fgets(line, sizeof(line), file) != NULL) {

        if (strstr(line, "west_lanes:") != NULL) {
            sscanf(line, "west_lanes: %d", &intersection->approaches[WEST].lane_count);
        }
        else if (strstr(line, "east_lanes:") != NULL) {
            sscanf(line, "east_lanes: %d", &intersection->approaches[EAST].lane_count);
        }
        else if (strstr(line, "north_lanes:") != NULL) {
            sscanf(line, "north_lanes: %d", &intersection->approaches[NORTH].lane_count);
        }
        else if (strstr(line, "south_lanes:") != NULL) {
            sscanf(line, "south_lanes: %d", &intersection->approaches[SOUTH].lane_count);
        }

        else if (strstr(line, "west_cars") != NULL) {
            current_direction = WEST;
        }
        else if (strstr(line, "east_cars") != NULL) {
            current_direction = EAST;
        }
        else if (strstr(line, "north_cars") != NULL) {
            current_direction = NORTH;
        }
        else if (strstr(line, "south_cars") != NULL) {
            current_direction = SOUTH;
        }

        else if (strstr(line, "}") != NULL) {
            current_direction = -1;
        }

        else if (current_direction != -1) {
            int lane;

            if (sscanf(line, " lane%d: %d", &lane, &value) == 2) { // were those two thingies read correctly?
                for (int i = 0; i < value; i++) {
                    add_vehicle(
                        &intersection->approaches[current_direction].lanes[lane - 1],
                        next_id++,
                        0
                    );
                }
            }
        }
    }

    int lanes_per_approach[4] = {
        [NORTH] = intersection->approaches[NORTH].lane_count,
        [SOUTH] = intersection->approaches[SOUTH].lane_count,
        [EAST] = intersection->approaches[EAST].lane_count,
        [WEST] = intersection->approaches[WEST].lane_count
    };

    int is_invalid = validate_lane_counts(lanes_per_approach);

    if (is_invalid != -1) {
        render_lane_count_error(is_invalid, lanes_per_approach[is_invalid]);
    }

    fclose(file);
}
