#include "simulation.h"
#include "lane.h"
#include <stdio.h>
#include <stdlib.h>

//changers light besed on phase
static void apply_phase(struct Intersection *intersection)
{
    enum LightState ns_light = RED;
    enum LightState ew_light = RED;

    if (intersection->phase == PHASE_NS) {
        ns_light = GREEN;
    } else {
        ew_light = GREEN;
    }

    intersection->approaches[NORTH].light = ns_light;
    intersection->approaches[SOUTH].light = ns_light;
    intersection->approaches[EAST].light = ew_light;
    intersection->approaches[WEST].light = ew_light;
}

//first car is removed when green
static void serve_green_approaches(struct Intersection *intersection)
{
    for (int i = 0; i < 4; i++) {
        struct Approach *approach = &intersection->approaches[i];

        if (approach->light != GREEN) {
            continue;
        }

        for (int l = 0; l < approach->lane_count; l++) {
            struct Vehicle served;

            int removed = remove_vehicle(&approach->lanes[l], &served);

            if (removed) {
                intersection->total_served++;
            }
        }
    }
}

//changes phases if timer is over greenduration
static void update_lights(struct Intersection *intersection)
{
    intersection->phase_timer++;

    if (intersection->phase_timer >= LIGHT_DURATION) {
        intersection->phase_timer = 0;

        if (intersection->phase == PHASE_NS) {
            intersection->phase = PHASE_EW;
        } else {
            intersection->phase = PHASE_NS;
        }

        apply_phase(intersection);
    }
}

static void spawn_vehicles(struct Intersection* intersection, int step)
{
    for (int i = 0; i < intersection->event_count; i++) {
        const struct ScenarioEvent *event = &intersection->events[i];

        if (event->step != step) {
            continue;
        }

        struct Lane *lane = &intersection->approaches[event->approach].lanes[event->lane];

        int added = add_vehicle(lane, i + 1, step);

        if (!added) {
            fprintf(stderr, "warning: lane full, vehicle %d dropped at step %d\n", i + 1, step);
        }
    }
}

static void spawn_random_vehicles(struct Intersection *intersection, int step)
{
    for (int i = 0; i < 4; i++) {
        struct Approach *approach = &intersection->approaches[i];

        double roll = (double)rand() / ((double)RAND_MAX + 1.0);

        if (roll >= intersection->spawn_probability[i]) {
            continue;
        }

        int lane_index = rand() % approach->lane_count;
        int id = intersection->next_vehicle_id++;

        if (!add_vehicle(&approach->lanes[lane_index], id, step)) {
            fprintf(stderr, "warning: lane full, vehicle %d dropped at step %d\n", id, step);
        }
    }
}

void simulation_init(struct Intersection *intersection)
{
    intersection->step = 0;
    intersection->total_served = 0;
    intersection->phase = PHASE_NS;
    intersection->phase_timer = 0;
    intersection->next_vehicle_id = intersection->event_count + 1;
    srand(intersection->seed);

    apply_phase(intersection);
    spawn_vehicles(intersection, 0);
    spawn_random_vehicles(intersection, 0);
}

void simulation_step(struct Intersection *intersection)
{
    serve_green_approaches(intersection);
    update_lights(intersection);
    intersection->step++;
    spawn_vehicles(intersection, intersection->step);
    spawn_random_vehicles(intersection, intersection->step);
}

int validate_lane_counts(const int counts[4])
{
    for (int i = 0; i < 4; i++) {
        if (counts[i] < MIN_LANES || counts[i] > MAX_LANES) {
            return i;
        }
    }
    return -1;
}