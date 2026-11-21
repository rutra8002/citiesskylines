#include "scenario.h"
#include "simulation.h"
#include "render.h"

#include <stdio.h>
#include <string.h>

#define BUFFER_SIZE 100
#define NAME_SIZE 16

static const char *const approach_names[4] = { "north", "south", "east", "west" };

static int approach_from_name(const char *name)
{
    for (int i = 0; i < 4; i++) {
        if (strcmp(name, approach_names[i]) == 0) {
            return i;
        }
    }
    return -1;
}

static int is_blank(const char *line)
{
    return line[strspn(line, " \t\r\n")] == '\0';
}

static int fail(int line_number, const char *message)
{
    fprintf(stderr, "scenario error, line %d: %s\n", line_number, message);
    return 0;
}

static int read_lane_count(struct Intersection *intersection, int line_number, const char *name, int value)
{
    int approach = approach_from_name(name);

    if (approach == -1) {
        return fail(line_number, "unknown approach in lane count");
    }
    if (value < MIN_LANES || value > MAX_LANES) {
        render_lane_count_error(approach, value);
        return 0;
    }
    intersection->approaches[approach].lane_count = value;
    return 1;
}

static int read_event(struct Intersection *intersection, int line_number, int step, const char *name, int lane)
{
    int approach = approach_from_name(name);

    if (approach == -1) {
        return fail(line_number, "unknown approach (use north/south/east/west)");
    }
    if (step < 0) {
        return fail(line_number, "step must not be negative");
    }
    if (lane < 1 || lane > intersection->approaches[approach].lane_count) {
        return fail(line_number, "lane number out of range for this approach");
    }
    if (intersection->event_count >= MAX_EVENTS) {
        return fail(line_number, "too many vehicles in scenario");
    }

    struct ScenarioEvent *event = &intersection->events[intersection->event_count++];
    event->step = step;
    event->approach = (enum ApproachId)approach;
    event->lane = lane - 1;
    return 1;
}



static int read_seed(struct Intersection *intersection, int line_number, int value)
{
    if (value < 0) {
        return fail(line_number, "seed must not be negative");
    }
    intersection->seed = (unsigned int)value;
    return 1;
}

static int read_traffic(struct Intersection *intersection, int line_number, const char *name, double value)
{
    int approach = approach_from_name(name);

    if (approach == -1) {
        return fail(line_number, "unknown approach in traffic probability");
    }
    if (value < 0.0 || value > 1.0) {
        return fail(line_number, "traffic probability must be between 0 and 1");
    }
    intersection->spawn_probability[approach] = value;
    return 1;
}


int scenario_load(const char *path, struct Intersection *intersection)
{
    FILE *file = fopen(path, "r");

    if (file == NULL) {
        fprintf(stderr, "error: cannot open scenario file '%s'\n", path);
        return 0;
    }

    char line[BUFFER_SIZE];
    char name[NAME_SIZE];
    int value, lane;
    double probability;
    int line_number = 0;

    while (fgets(line, sizeof(line), file) != NULL) {
        line_number++;

        if (is_blank(line)) {
            continue;
        }

        int is_gut;

        if (sscanf(line, "%15[a-z]_lanes: %d", name, &value) == 2) {
            is_gut = read_lane_count(intersection, line_number, name, value);
        } else if (sscanf(line, "%15[a-z]_traffic: %lf", name, &probability) == 2) {
            is_gut = read_traffic(intersection, line_number, name, probability);
        } else if (sscanf(line, "seed: %d", &value) == 1) {
            is_gut = read_seed(intersection, line_number, value);
        } else if (sscanf(line, "%d %15s %d", &value, name, &lane) == 3) {
            is_gut = read_event(intersection, line_number, value, name, lane);
        } else {
            is_gut = fail(line_number, "invalid line");
        }

        if (!is_gut) {
            fclose(file);
            return 0;
        }
    }
    fclose(file);

    int lanes_per_approach[4] = {
        [NORTH] = intersection->approaches[NORTH].lane_count,
        [SOUTH] = intersection->approaches[SOUTH].lane_count,
        [EAST] = intersection->approaches[EAST].lane_count,
        [WEST] = intersection->approaches[WEST].lane_count
    };

    int invalid = validate_lane_counts(lanes_per_approach);

    if (invalid != -1) {
        render_lane_count_error(invalid, lanes_per_approach[invalid]);
        return 0;
    }
    return 1;
}