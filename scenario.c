#include "scenario.h"

#include <stdio.h>
#include <string.h>

#define BUFFER_SIZE 100
#define ERROR_SIZE 200  // longest error message kept, in characters

static char last_error[ERROR_SIZE];

const char *scenario_last_error()
{
    return last_error;
}

static int fail(int line_number, const char *message)
{
    snprintf(last_error, sizeof(last_error), "scenario error, line %d: %s", line_number, message);
    return 0;
}

static int read_lane_count(struct Config *config, int line_number, const char *name, int value)
{
    int approach = approach_from_name(name);

    if (approach == -1) {
        return fail(line_number, "unknown approach in lane count");
    }
    if (value < MIN_LANES || value > MAX_LANES) {
        snprintf(last_error, sizeof(last_error), "scenario error, line %d: lane count %d for approach '%s' out of range (allowed: %d-%d)", line_number, value, approach_names[approach], MIN_LANES, MAX_LANES);
        return 0;
    }
    config->lane_count[approach] = value;
    return 1;
}

// the upper lane limit is checked later in check_events, lane counts may come after events in the file
static int read_event(struct Config *config, int line_number, int step, const char *name, int lane, bool privileged)
{
    int approach = approach_from_name(name);

    if (approach == -1) {
        return fail(line_number, "unknown approach (use north/south/east/west)");
    }
    if (step < 0) {
        return fail(line_number, "step must not be negative");
    }
    if (lane < 1) {
        return fail(line_number, "lane number must be at least 1");
    }
    if (config->event_count >= MAX_EVENTS) {
        return fail(line_number, "too many vehicles in scenario");
    }

    struct ScenarioEvent *event = &config->events[config->event_count++];
    event->step = step;
    event->approach = (enum ApproachId)approach;
    event->lane = lane - 1;
    event->privileged = privileged;
    return 1;
}

static int read_light_duration(struct Config *config, int line_number, int value)
{
    if (value < 1 || value > MAX_LIGHT_DURATION) {
        snprintf(last_error, sizeof(last_error), "scenario error, line %d: light duration %d out of range (allowed: 1-%d)", line_number, value, MAX_LIGHT_DURATION);
        return 0;
    }
    config->light_duration = value;
    return 1;
}

static int read_traffic(struct Config *config, int line_number, const char *name, double value)
{
    int approach = approach_from_name(name);

    if (approach == -1) {
        return fail(line_number, "unknown approach in traffic probability");
    }
    if (value < 0.0 || value > 1.0) {
        return fail(line_number, "traffic probability must be between 0 and 1");
    }
    config->spawn_probability[approach] = value;
    return 1;
}

static int check_lane_counts_set(const struct Config *config)
{
    for (int i = 0; i < APPROACH_COUNT; i++) {
        if (config->lane_count[i] == 0) {
            snprintf(last_error, sizeof(last_error), "scenario error: missing lane count for approach '%s' (use %s_lanes: N)", approach_names[i], approach_names[i]);
            return 0;
        }
    }
    return 1;
}

static int check_events(const struct Config *config)
{
    for (int i = 0; i < config->event_count; i++) {
        const struct ScenarioEvent *event = &config->events[i];
        int lanes = config->lane_count[event->approach];

        if (event->lane >= lanes) {
            snprintf(last_error, sizeof(last_error), "scenario error: vehicle %d (step %d): lane %d does not exist on approach '%s' (it has %d)", i + 1, event->step, event->lane + 1, approach_names[event->approach], lanes);
            return 0;
        }
    }
    return 1;
}

static int parse_line(struct Config *config, const char *line, int line_number)
{
    char name[NAME_SIZE];
    int value, lane;
    int used;
    double probability;

    used = 0;
    if (sscanf(line, NAME_SCAN "_lanes: %d %n", name, &value, &used) == 2 && is_blank(line + used)) {
        return read_lane_count(config, line_number, name, value);
    }

    used = 0;
    if (sscanf(line, NAME_SCAN "_traffic: %lf %n", name, &probability, &used) == 2 && is_blank(line + used)) {
        return read_traffic(config, line_number, name, probability);
    }

    used = 0;
    if (sscanf(line, "%d " NAME_TOKEN_SCAN " %d emergency %n", &value, name, &lane, &used) == 3 && is_blank(line + used)) {
        return read_event(config, line_number, value, name, lane, true);
    }

    used = 0;
    if (sscanf(line, "%d " NAME_TOKEN_SCAN " %d %n", &value, name, &lane, &used) == 3 && is_blank(line + used)) {
        return read_event(config, line_number, value, name, lane, false);
    }

    used = 0;
    if (sscanf(line, "light_duration: %d %n", &value, &used) == 1 && is_blank(line + used)) {
        return read_light_duration(config, line_number, value);
    }

    return fail(line_number, "invalid line");
}

int scenario_load(const char *path, struct Config *config)
{
    last_error[0] = '\0';

    FILE *file = fopen(path, "r");

    if (file == NULL) {
        snprintf(last_error, sizeof(last_error), "error: cannot open scenario file '%s'", path);
        return 0;
    }

    char line[BUFFER_SIZE];
    int line_number = 0;

    while (fgets(line, sizeof(line), file) != NULL) {
        line_number++;

        if (strchr(line, '\n') == NULL && !feof(file)) {
            fclose(file);
            return fail(line_number, "line too long");
        }
        if (is_blank(line)) {
            continue;
        }

        if (!parse_line(config, line, line_number)) {
            fclose(file);
            return 0;
        }
    }
    fclose(file);

    if (config->light_duration == 0) {
        config->light_duration = DEFAULT_LIGHT_DURATION;
    }

    return check_lane_counts_set(config) && check_events(config);
}