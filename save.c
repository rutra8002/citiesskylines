#include "save.h"

#include "lane.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

#define BUFFER_SIZE 100
#define MAX_SAVED_CARS 100000 // cars allowed in one lane of a save file, protects against absurd values
#define NOT_STATE_LINE (-1)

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

    // car: <approach> <lane> <id> <arrival step> <maneuver> <privileged>
    for (int i = 0; i < APPROACH_COUNT; i++) {
        const struct Approach *approach = &intersection->approaches[i];

        for (int l = 0; l < approach->lane_count; l++) {
            for (const struct VehicleNode *node = approach->lanes[l].head; node != NULL; node = node->next) {
                const struct Vehicle *vehicle = &node->vehicle;

                fprintf(file, "car: %s %d %d %d %d %d\n", approach_names[i], l + 1, vehicle->id, vehicle->arrival_step, (int)vehicle->maneuver, vehicle->privileged ? 1 : 0);
            }
        }
    }

    return fclose(file) == 0;
}

static int fail(char *error, int line_number, const char *message)
{
    snprintf(error, ERROR_SIZE, "save error, line %d: %s", line_number, message);
    return 0;
}

static int read_approach_stat(int line_number, const char *name, int value, int target[APPROACH_COUNT], char *error)
{
    int approach = approach_from_name(name);

    if (approach == -1) {
        return fail(error, line_number, "unknown approach in statistics");
    }
    if (value < 0) {
        return fail(error, line_number, "statistic must not be negative");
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

static int read_state_value(struct Intersection *state, int line_number, const char *key, long number, char *error)
{
    int *field = state_int_field(state, key);

    if (field != NULL) {
        if (number < 0 || number > INT_MAX) {
            return fail(error, line_number, "value out of range");
        }
        *field = (int)number;
        return 1;
    }
    if (strcmp(key, "phase") == 0) {
        if (number != PHASE_NS && number != PHASE_EW) {
            return fail(error, line_number, "phase must be 0 (north-south) or 1 (east-west)");
        }
        state->phase = (enum Phase)number;
        return 1;
    }
    if (strcmp(key, "total_wait") == 0) {
        if (number < 0) {
            return fail(error, line_number, "value must not be negative");
        }
        state->stats.total_wait = number;
        return 1;
    }
    return NOT_STATE_LINE;
}

// cars are written in queue order, so appending while parsing rebuilds the same queues
static int read_car(struct Intersection *state, const struct Config *config, int line_number, const char *name, int lane, int id, int arrival, int maneuver, int privileged, char *error)
{
    int approach = approach_from_name(name);

    if (approach == -1) {
        return fail(error, line_number, "unknown approach in car entry");
    }
    if (lane < 1 || lane > config->lane_count[approach]) {
        return fail(error, line_number, "cars entry: this lane does not exist in the scenario");
    }
    if (id <= 0 || id >= state->next_vehicle_id) {
        return fail(error, line_number, "cars entry: vehicle id out of range");
    }
    if (arrival < 0 || arrival > state->step) {
        return fail(error, line_number, "cars entry: arrival step out of range");
    }
    if (maneuver < MANEUVER_LEFT || maneuver > MANEUVER_RIGHT) {
        return fail(error, line_number, "cars entry: unknown maneuver");
    }
    if (privileged != 0 && privileged != 1) {
        return fail(error, line_number, "cars entry: privileged must be 0 or 1");
    }

    struct Lane *target = &state->approaches[approach].lanes[lane - 1];

    if (count_vehicles(target) >= MAX_SAVED_CARS) {
        return fail(error, line_number, "cars entry: too many cars in one lane");
    }
    if (!add_vehicle(target, id, arrival, privileged, (enum Maneuver)maneuver)) {
        return fail(error, line_number, "out of memory");
    }
    return 1;
}

static int parse_line(struct Intersection *state, const struct Config *config, const char *line, int line_number, char *error)
{
    char key[KEY_SIZE], name[NAME_SIZE];
    long number;
    int value, lane, id, arrival, maneuver, privileged, used;

    used = 0;
    if (sscanf(line, KEY_SCAN ": %ld %n", key, &number, &used) == 2 && is_blank(line + used)) {
        int result = read_state_value(state, line_number, key, number, error);

        if (result != NOT_STATE_LINE) {
            return result;
        }
    }

    used = 0;
    if (sscanf(line, NAME_SCAN "_served: %d %n", name, &value, &used) == 2 && is_blank(line + used)) {
        return read_approach_stat(line_number, name, value, state->stats.served, error);
    }

    used = 0;
    if (sscanf(line, NAME_SCAN "_max_queue: %d %n", name, &value, &used) == 2 && is_blank(line + used)) {
        return read_approach_stat(line_number, name, value, state->stats.max_queue, error);
    }

    used = 0;
    if (sscanf(line, "car: " NAME_TOKEN_SCAN " %d %d %d %d %d %n", name, &lane, &id, &arrival, &maneuver, &privileged, &used) == 6 && is_blank(line + used)) {
        return read_car(state, config, line_number, name, lane, id, arrival, maneuver, privileged, error);
    }

    return fail(error, line_number, "invalid line");
}

static int check_saved_state(const struct Config *config, const struct Intersection *state, char *error)
{
    if (state->phase_timer >= config->light_duration) {
        snprintf(error, ERROR_SIZE, "save error: phase_timer %d is not below light_duration %d", state->phase_timer, config->light_duration);
        return 0;
    }
    if (state->next_vehicle_id <= config->event_count) {
        snprintf(error, ERROR_SIZE, "save error: next_vehicle_id overlaps scenario vehicle ids");
        return 0;
    }
    return 1;
}

int save_load(const char *path, const struct Config *config, struct Intersection *state, char *error)
{
    error[0] = '\0';

    FILE *file = fopen(path, "r");

    if (file == NULL) {
        snprintf(error, ERROR_SIZE, "error: cannot open save file '%s'", path);
        return 0;
    }

    char line[BUFFER_SIZE];
    int line_number = 0;

    while (fgets(line, sizeof(line), file) != NULL) {
        line_number++;

        if (strchr(line, '\n') == NULL && !feof(file)) {
            fclose(file);
            return fail(error, line_number, "line too long");
        }
        if (is_blank(line)) {
            continue;
        }
        if (!parse_line(state, config, line, line_number, error)) {
            fclose(file);
            return 0;
        }
    }
    fclose(file);

    return check_saved_state(config, state, error);
}
