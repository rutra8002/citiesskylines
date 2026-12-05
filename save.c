#include "save.h"

#include "lane.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

#define BUFFER_SIZE 100
#define ERROR_SIZE 200        // longest error message kept, in characters
#define MAX_SAVED_CARS 100000 // cars allowed in one lane of a save file, protects against absurd values
#define NOT_STATE_LINE (-1)

static char last_error[ERROR_SIZE];

const char *save_last_error()
{
    return last_error;
}

int save_state(const char *path, const struct Intersection *intersection)
{
    FILE *file = fopen(path, "w");

    if (file == NULL) {
        return 0;
    }

    fprintf(file, "step: %d\n", intersection->step);
    fprintf(file, "phase: %d\n", (int)intersection->phase);
    fprintf(file, "phase_timer: %d\n", intersection->phase_timer);
    fprintf(file, "total_served: %d\n", intersection->total_served);
    fprintf(file, "next_vehicle_id: %d\n", intersection->next_vehicle_id);
    fprintf(file, "total_wait: %ld\n", intersection->stats.total_wait);

    for (int i = 0; i < APPROACH_COUNT; i++) {
        fprintf(file, "%s_served: %d\n", approach_names[i], intersection->stats.served[i]);
        fprintf(file, "%s_max_queue: %d\n", approach_names[i], intersection->stats.max_queue[i]);
    }

    // number of cars waiting in every lane
    for (int i = 0; i < APPROACH_COUNT; i++) {
        const struct Approach *approach = &intersection->approaches[i];

        for (int l = 0; l < approach->lane_count; l++) {
            fprintf(file, "cars: %s %d %d\n", approach_names[i], l + 1, count_vehicles(&approach->lanes[l]));
        }
    }

    return fclose(file) == 0;
}

static int fail(int line_number, const char *message)
{
    snprintf(last_error, sizeof(last_error), "save error, line %d: %s", line_number, message);
    return 0;
}

static int read_approach_stat(int line_number, const char *name, int value, int target[APPROACH_COUNT])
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
    return NOT_STATE_LINE;
}

static int read_car_count(const struct Config *config, int cars[APPROACH_COUNT][MAX_LANES], int line_number, const char *name, int lane, int count)
{
    int approach = approach_from_name(name);

    if (approach == -1) {
        return fail(line_number, "unknown approach in cars entry");
    }
    if (lane < 1 || lane > config->lane_count[approach]) {
        return fail(line_number, "cars entry: this lane does not exist in the scenario");
    }
    if (count < 0 || count > MAX_SAVED_CARS) {
        return fail(line_number, "cars entry: number of cars out of range");
    }
    cars[approach][lane - 1] = count;
    return 1;
}

static int parse_line(struct Intersection *state, const struct Config *config, int cars[APPROACH_COUNT][MAX_LANES], const char *line, int line_number)
{
    char key[KEY_SIZE], name[NAME_SIZE];
    long number;
    int value, lane, count, used;

    used = 0;
    if (sscanf(line, KEY_SCAN ": %ld %n", key, &number, &used) == 2 && is_blank(line + used)) {
        int result = read_state_value(state, line_number, key, number);

        if (result != NOT_STATE_LINE) {
            return result;
        }
    }

    used = 0;
    if (sscanf(line, NAME_SCAN "_served: %d %n", name, &value, &used) == 2 && is_blank(line + used)) {
        return read_approach_stat(line_number, name, value, state->stats.served);
    }

    used = 0;
    if (sscanf(line, NAME_SCAN "_max_queue: %d %n", name, &value, &used) == 2 && is_blank(line + used)) {
        return read_approach_stat(line_number, name, value, state->stats.max_queue);
    }

    used = 0;
    if (sscanf(line, "cars: " NAME_TOKEN_SCAN " %d %d %n", name, &lane, &count, &used) == 3 && is_blank(line + used)) {
        return read_car_count(config, cars, line_number, name, lane, count);
    }

    return fail(line_number, "invalid line");
}

static int check_saved_state(const struct Config *config, const struct Intersection *state)
{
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

// wczytane auta sa zwykle (zapis nie przechowuje flagi uprzywilejowania)
static int restore_cars(struct Intersection *state, const struct Config *config, int cars[APPROACH_COUNT][MAX_LANES])
{
    for (int i = 0; i < APPROACH_COUNT; i++) {
        for (int l = 0; l < config->lane_count[i]; l++) {
            for (int n = 0; n < cars[i][l]; n++) {
                if (!add_vehicle(&state->approaches[i].lanes[l], state->next_vehicle_id++, state->step, false, random_maneuver())) {
                    snprintf(last_error, sizeof(last_error), "save error: out of memory");
                    return 0;
                }
            }
        }
    }
    return 1;
}

int save_load(const char *path, const struct Config *config, struct Intersection *state)
{
    last_error[0] = '\0';

    FILE *file = fopen(path, "r");

    if (file == NULL) {
        snprintf(last_error, sizeof(last_error), "error: cannot open save file '%s'", path);
        return 0;
    }

    int cars[APPROACH_COUNT][MAX_LANES] = {0};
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
        if (!parse_line(state, config, cars, line, line_number)) {
            fclose(file);
            return 0;
        }
    }
    fclose(file);

    return check_saved_state(config, state) && restore_cars(state, config, cars);
}