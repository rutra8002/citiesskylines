#include "scenario.h"

#include "lane.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

#define BUFFER_SIZE 100
#define NAME_SIZE 16
#define ERROR_SIZE 200  // longest error message kept, in characters

static char last_error[ERROR_SIZE];

const char *scenario_last_error()
{
    return last_error;
}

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
static int read_event(struct Config *config, int line_number, int step, const char *name, int lane)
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
    return 1;
}

static int read_seed(struct Config *config, int line_number, int value)
{
    if (value < 0) {
        return fail(line_number, "seed must not be negative");
    }
    config->seed = (unsigned int)value;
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
    for (int i = 0; i < 4; i++) {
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

#define NOT_STATE_LINE (-1)

static int read_approach_stat(int line_number, const char *name, int value, int target[4])
{
    int approach = approach_from_name(name);

    if (approach == -1) {
        return fail(line_number, "unknown approach in statistics");
    }
    if (value < 0) {
        return fail(line_number, "statistic must not be negative");
    }
    target[approach] = value;
    return 1;
}

static int read_queued_vehicle(struct Intersection *state, int line_number, const char *name, int lane, int id, int arrival)
{
    int approach = approach_from_name(name);

    if (approach == -1) {
        return fail(line_number, "unknown approach in queue entry");
    }
    if (lane < 1 || lane > MAX_LANES) {
        return fail(line_number, "queue entry: lane out of range");
    }
    if (arrival < 0) {
        return fail(line_number, "queue entry: arrival step must not be negative");
    }
    if (!add_vehicle(&state->approaches[approach].lanes[lane - 1], id, arrival)) {
        return fail(line_number, "queue entry: lane is full");
    }
    return 1;
}

// returns the int field of the state that belongs to a key, or NULL
static int *state_int_field(struct Intersection *state, const char *key)
{
    if (strcmp(key, "step") == 0) return &state->step;
    if (strcmp(key, "phase_timer") == 0) return &state->phase_timer;
    if (strcmp(key, "total_served") == 0) return &state->total_served;
    if (strcmp(key, "next_vehicle_id") == 0) return &state->next_vehicle_id;
    return NULL;
}

static int read_state_value(struct Intersection *state, int line_number, const char *key, long number)
{
    int *field = state_int_field(state, key);

    if (field != NULL) {
        if (number < 0 || number > INT_MAX) {
            return fail(line_number, "value out of range");
        }
        *field = (int)number;
        return 1;
    }
    if (strcmp(key, "phase") == 0) {
        if (number != PHASE_NS && number != PHASE_EW) {
            return fail(line_number, "phase must be 0 (north-south) or 1 (east-west)");
        }
        state->phase = (enum Phase)number;
        return 1;
    }
    if (strcmp(key, "total_wait") == 0) {
        if (number < 0) {
            return fail(line_number, "value must not be negative");
        }
        state->stats.total_wait = number;
        return 1;
    }
    if (strcmp(key, "rand_calls") == 0) {
        if (number < 0) {
            return fail(line_number, "value must not be negative");
        }
        state->rand_calls = number;
        return 1;
    }
    return NOT_STATE_LINE;
}

// handles lines that only appear in save files; NOT_STATE_LINE means "not mine, try the scenario parser"
static int parse_state_line(struct Intersection *state, const char *line, int line_number)
{
    char key[32], name[NAME_SIZE];
    long number;
    int value, lane, id, arrival, used;

    used = 0;
    if (sscanf(line, "%31[a-z_]: %ld %n", key, &number, &used) == 2 && is_blank(line + used)) {
        int result = read_state_value(state, line_number, key, number);

        if (result != NOT_STATE_LINE) {
            return result;
        }
    }

    used = 0;
    if (sscanf(line, "%15[a-z]_served: %d %n", name, &value, &used) == 2 && is_blank(line + used)) {
        return read_approach_stat(line_number, name, value, state->stats.served);
    }

    used = 0;
    if (sscanf(line, "%15[a-z]_max_queue: %d %n", name, &value, &used) == 2 && is_blank(line + used)) {
        return read_approach_stat(line_number, name, value, state->stats.max_queue);
    }

    used = 0;
    if (sscanf(line, "queue: %15s %d %d %d %n", name, &lane, &id, &arrival, &used) == 4 && is_blank(line + used)) {
        return read_queued_vehicle(state, line_number, name, lane, id, arrival);
    }

    return NOT_STATE_LINE;
}

// save must fit the scenario data
static int check_saved_state(const struct Config *config, const struct Intersection *state)
{
    for (int i = 0; i < 4; i++) {
        for (int l = config->lane_count[i]; l < MAX_LANES; l++) {
            if (state->approaches[i].lanes[l].count > 0) {
                snprintf(last_error, sizeof(last_error), "save error: vehicles queued in lane %d of approach '%s', which does not exist", l + 1, approach_names[i]);
                return 0;
            }
        }
    }
    if (state->phase_timer >= config->light_duration) {
        snprintf(last_error, sizeof(last_error), "save error: phase_timer %d is not below light_duration %d", state->phase_timer, config->light_duration);
        return 0;
    }
    if (state->next_vehicle_id <= config->event_count) {
        snprintf(last_error, sizeof(last_error), "save error: next_vehicle_id overlaps scenario vehicle ids");
        return 0;
    }
    return 1;
}

static int parse_line(struct Config *config, struct Intersection *state, const char *line, int line_number)
{
    char name[NAME_SIZE];
    int value, lane;
    int used;
    double probability;

    int state_result = parse_state_line(state, line, line_number);

    if (state_result != NOT_STATE_LINE) {
        if (state_result == 1) {
            config->has_saved_state = true;
        }
        return state_result;
    }

    used = 0;
    if (sscanf(line, "%15[a-z]_lanes: %d %n", name, &value, &used) == 2 && is_blank(line + used)) {
        return read_lane_count(config, line_number, name, value);
    }

    used = 0;
    if (sscanf(line, "%15[a-z]_traffic: %lf %n", name, &probability, &used) == 2 && is_blank(line + used)) {
        return read_traffic(config, line_number, name, probability);
    }

    used = 0;
    if (sscanf(line, "seed: %d %n", &value, &used) == 1 && is_blank(line + used)) {
        return read_seed(config, line_number, value);
    }

    used = 0;
    if (sscanf(line, "%d %15s %d %n", &value, name, &lane, &used) == 3 && is_blank(line + used)) {
        return read_event(config, line_number, value, name, lane);
    }

    used = 0;
    if (sscanf(line, "light_duration: %d %n", &value, &used) == 1 && is_blank(line + used)) {
        return read_light_duration(config, line_number, value);
    }

    return fail(line_number, "invalid line");
}

int scenario_load(const char *path, struct Config *config, struct Intersection *state)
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

        int line_valid = parse_line(config, state, line, line_number);

        if (!line_valid) {
            fclose(file);
            return 0;
        }
    }
    fclose(file);

    if (config->light_duration == 0) {
        config->light_duration = DEFAULT_LIGHT_DURATION;
    }

    if (!check_lane_counts_set(config) || !check_events(config)) {
        return 0;
    }
    if (config->has_saved_state) {
        return check_saved_state(config, state);
    }
    return 1;
}