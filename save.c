#include "save.h"

#include <stdio.h>

// the first part of a save is a normal scenario file
static void write_scenario_part(FILE *file, const struct Config *config)
{
    for (int i = 0; i < 4; i++) {
        fprintf(file, "%s_lanes: %d\n", approach_names[i], config->lane_count[i]);
    }
    fprintf(file, "seed: %u\n", config->seed);
    fprintf(file, "light_duration: %d\n", config->light_duration);
    for (int i = 0; i < 4; i++) {
        fprintf(file, "%s_traffic: %g\n", approach_names[i], config->spawn_probability[i]);
    }
    for (int i = 0; i < config->event_count; i++) {
        const struct ScenarioEvent *event = &config->events[i];

        fprintf(file, "%d %s %d\n", event->step, approach_names[event->approach], event->lane + 1);
    }
}

// the second part is the state of the running simulation
static void write_state_part(FILE *file, const struct Intersection *intersection)
{
    fprintf(file, "step: %d\n", intersection->step);
    fprintf(file, "phase: %d\n", (int)intersection->phase);
    fprintf(file, "phase_timer: %d\n", intersection->phase_timer);
    fprintf(file, "total_served: %d\n", intersection->total_served);
    fprintf(file, "next_vehicle_id: %d\n", intersection->next_vehicle_id);
    fprintf(file, "total_wait: %ld\n", intersection->stats.total_wait);
    fprintf(file, "rand_calls: %ld\n", intersection->rand_calls);

    for (int i = 0; i < 4; i++) {
        fprintf(file, "%s_served: %d\n", approach_names[i], intersection->stats.served[i]);
        fprintf(file, "%s_max_queue: %d\n", approach_names[i], intersection->stats.max_queue[i]);
    }

    for (int i = 0; i < 4; i++) {
        const struct Approach *approach = &intersection->approaches[i];

        for (int l = 0; l < approach->lane_count; l++) {
            const struct Lane *lane = &approach->lanes[l];

            for (const struct VehicleNode *node = lane->head; node != NULL; node = node->next) {
                fprintf(file, "queue: %s %d %d %d\n", approach_names[i], l + 1, node->vehicle.id, node->vehicle.arrival_step);
            }
        }
    }
}

int save_state(const char *path, const struct Config *config, const struct Intersection *intersection)
{
    FILE *file = fopen(path, "w");

    if (file == NULL) {
        return 0;
    }

    write_scenario_part(file, config);
    write_state_part(file, intersection);

    return fclose(file) == 0;
}