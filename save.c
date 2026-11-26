#include "save.h"
#include "simulation.h"

#include <stdio.h>
#include <string.h>

// reads one "key value" line and checks the key
static int read_field(FILE *file, const char *key, long *value)
{
    char name[32];

    return fscanf(file, "%31s %ld", name, value) == 2 && strcmp(name, key) == 0;
}

int save_state(const char *path, const struct Intersection *intersection)
{
    FILE *file = fopen(path, "w");

    if (file == NULL) {
        return 0;
    }

    fprintf(file, "step %d\n", intersection->step);
    fprintf(file, "phase %d\n", (int)intersection->phase);
    fprintf(file, "phase_timer %d\n", intersection->phase_timer);
    fprintf(file, "total_served %d\n", intersection->total_served);
    fprintf(file, "next_vehicle_id %d\n", intersection->next_vehicle_id);
    fprintf(file, "total_wait %ld\n", intersection->stats.total_wait);

    for (int i = 0; i < 4; i++) {
        fprintf(file, "stats %d %d %d\n", i, intersection->stats.served[i], intersection->stats.max_queue[i]);
    }

    for (int i = 0; i < 4; i++) {
        const struct Approach *approach = &intersection->approaches[i];

        for (int l = 0; l < approach->lane_count; l++) {
            const struct Lane *lane = &approach->lanes[l];

            fprintf(file, "lane %d %d %d\n", i, l, lane->count);
            for (int v = 0; v < lane->count; v++) {
                fprintf(file, "%d %d\n", lane->vehicles[v].id, lane->vehicles[v].arrival_step);
            }
        }
    }

    return fclose(file) == 0;
}

int load_state(const char *path, const struct Config *config, struct Intersection *intersection)
{
    FILE *file = fopen(path, "r");

    if (file == NULL) {
        return 0;
    }

    struct Intersection loaded = {0};
    long step = 0, phase = 0, timer = 0, total_served = 0, next_id = 0, total_wait = 0;
    int ok = read_field(file, "step", &step)
          && read_field(file, "phase", &phase)
          && read_field(file, "phase_timer", &timer)
          && read_field(file, "total_served", &total_served)
          && read_field(file, "next_vehicle_id", &next_id)
          && read_field(file, "total_wait", &total_wait);

    if (ok && (step < 0 || (phase != PHASE_NS && phase != PHASE_EW) || timer < 0)) {
        ok = 0;
    }

    loaded.step = (int)step;
    loaded.phase = (enum Phase)phase;
    loaded.phase_timer = (int)timer;
    loaded.total_served = (int)total_served;
    loaded.next_vehicle_id = (int)next_id;
    loaded.stats.total_wait = total_wait;

    for (int i = 0; i < 4; i++) {
        loaded.approaches[i].lane_count = config->lane_count[i];  // lane layout comes from the scenario
    }

    for (int i = 0; i < 4 && ok; i++) {
        int index, served, max_queue;

        ok = fscanf(file, " stats %d %d %d", &index, &served, &max_queue) == 3 && index == i;
        loaded.stats.served[i] = served;
        loaded.stats.max_queue[i] = max_queue;
    }

    for (int i = 0; i < 4 && ok; i++) {
        struct Approach *approach = &loaded.approaches[i];

        for (int l = 0; l < approach->lane_count && ok; l++) {
            struct Lane *lane = &approach->lanes[l];
            int saved_approach, saved_lane, count;

            ok = fscanf(file, " lane %d %d %d", &saved_approach, &saved_lane, &count) == 3
              && saved_approach == i && saved_lane == l
              && count >= 0 && count <= MAX_LANE_CAPACITY;

            for (int v = 0; v < count && ok; v++) {
                ok = fscanf(file, "%d %d", &lane->vehicles[v].id, &lane->vehicles[v].arrival_step) == 2;
            }
            if (ok) {
                lane->count = count;
            }
        }
    }

    fclose(file);

    if (!ok) {
        return 0;  // the running simulation is left untouched
    }

    simulation_apply_phase(&loaded);  // sets the lights from the loaded phase
    *intersection = loaded;
    return 1;
}