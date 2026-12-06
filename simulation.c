#include "simulation.h"
#include "lane.h"
#include "ui/animation.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

void simulation_apply_phase(struct Intersection *intersection)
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

static void serve_green_approaches(struct Intersection *intersection, struct Animation *animation)
{
    for (int i = 0; i < APPROACH_COUNT; i++) {
        struct Approach *approach = &intersection->approaches[i];

        if (approach->light != GREEN) {
            continue;
        }

        for (int l = 0; l < approach->lane_count; l++) {
            struct Vehicle front;

            // a car leaves its lane only when the intersection can take it (there is no korek)
            if (lane_front(&approach->lanes[l], &front) &&
                animation_admit(animation, intersection, (enum ApproachId)i, l, front)) {
                remove_vehicle(&approach->lanes[l], &front);
                intersection->total_served++;
                intersection->stats.served[i]++;
                intersection->stats.total_wait += intersection->step - front.arrival_step;
            }
        }
    }
}

static bool phase_has_privileged(const struct Intersection *intersection, enum Phase phase)
{
    int first;

    if (phase == PHASE_NS) {
        first = NORTH;
    } else {
        first = EAST;
    }

    if (approach_has_privileged(&intersection->approaches[first])) {
        return true;
    }
    if (approach_has_privileged(&intersection->approaches[first + 1])) {
        return true;
    }
    return false;
}

static void switch_for_privileged(struct Intersection *intersection)
{
    enum Phase other;

    if (intersection->phase == PHASE_NS) {
        other = PHASE_EW;
    } else {
        other = PHASE_NS;
    }

    if (phase_has_privileged(intersection, intersection->phase)) {
        return;  // uprzyliwejowany ma zielone
    }

    if (phase_has_privileged(intersection, other)) {
        intersection->phase = other;
        intersection->phase_timer = 0;
        simulation_apply_phase(intersection);
    }
}

static void update_lights(struct Intersection *intersection, const struct Config *config)
{
    if (phase_has_privileged(intersection, intersection->phase)) {
        intersection->phase_timer = 0;
        return;
    }

    intersection->phase_timer++;

    if (intersection->phase_timer >= config->light_duration) {
        intersection->phase_timer = 0;

        if (intersection->phase == PHASE_NS) {
            intersection->phase = PHASE_EW;
        } else {
            intersection->phase = PHASE_NS;
        }

        simulation_apply_phase(intersection);
    }
}

static void spawn_vehicles(struct Intersection *intersection, const struct Config *config, int step)
{
    for (int i = 0; i < config->event_count; i++) {
        const struct ScenarioEvent *event = &config->events[i];

        if (event->step != step) {
            continue;
        }

        struct Lane *lane = &intersection->approaches[event->approach].lanes[event->lane];

        if (!add_vehicle(lane, i + 1, step, event->privileged, random_maneuver())) {
            fprintf(stderr, "warning: out of memory, vehicle %d dropped at step %d\n", i + 1, step);
        }
    }
}

static void spawn_random_vehicles(struct Intersection *intersection, const struct Config *config, int step)
{
    for (int i = 0; i < APPROACH_COUNT; i++) {
        struct Approach *approach = &intersection->approaches[i];

        double roll = (double)rand() / ((double)RAND_MAX + 1.0);  // in [0, 1)

        if (roll >= config->spawn_probability[i]) {
            continue;
        }

        int lane_index = rand() % approach->lane_count;
        int id = intersection->next_vehicle_id++;

        if (!add_vehicle(&approach->lanes[lane_index], id, step, false, random_maneuver())) {
            fprintf(stderr, "warning: out of memory, vehicle %d dropped at step %d\n", id, step);
        }
    }
}

static void update_max_queues(struct Intersection *intersection)
{
    for (int i = 0; i < APPROACH_COUNT; i++) {
        int length = approach_queue_length(&intersection->approaches[i]);

        if (length > intersection->stats.max_queue[i]) {
            intersection->stats.max_queue[i] = length;
        }
    }
}

void simulation_init(struct Intersection *intersection, const struct Config *config)
{
    for (int i = 0; i < APPROACH_COUNT; i++) {
        intersection->approaches[i].lane_count = config->lane_count[i];
    }

    intersection->step = 0;
    intersection->total_served = 0;
    intersection->phase = PHASE_NS;
    intersection->phase_timer = 0;
    intersection->next_vehicle_id = config->event_count + 1;
    intersection->stats = (struct Stats){0};
    srand((unsigned int)time(NULL));

    simulation_apply_phase(intersection);
    spawn_vehicles(intersection, config, 0);
    spawn_random_vehicles(intersection, config, 0);
    update_max_queues(intersection);
}

void simulation_step(struct Intersection *intersection, const struct Config *config, struct Animation *animation)
{
    switch_for_privileged(intersection);
    serve_green_approaches(intersection, animation);
    update_lights(intersection, config);
    intersection->step++;
    spawn_vehicles(intersection, config, intersection->step);
    spawn_random_vehicles(intersection, config, intersection->step);
    update_max_queues(intersection);
}

// continues a simulation whose state was loaded from a save file
void simulation_resume(struct Intersection *intersection, const struct Config *config)
{
    for (int i = 0; i < APPROACH_COUNT; i++) {
        intersection->approaches[i].lane_count = config->lane_count[i];
    }

    srand((unsigned int)time(NULL));
    simulation_apply_phase(intersection);
}

void simulation_reset(struct Intersection *intersection)
{
    for (int i = 0; i < APPROACH_COUNT; i++) {
        for (int l = 0; l < MAX_LANES; l++) {
            lane_clear(&intersection->approaches[i].lanes[l]);
        }
    }

    *intersection = (struct Intersection){0};
}