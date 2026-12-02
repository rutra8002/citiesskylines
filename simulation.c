#include "simulation.h"
#include "lane.h"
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

static void start_moving(struct Intersection *intersection, enum ApproachId from, int lane, const struct Vehicle *vehicle)
{
    if (intersection->moving_count >= MAX_MOVING) {
        return;
    }

    intersection->moving[intersection->moving_count++] = (struct MovingVehicle){
        .vehicle = *vehicle,
        .from = from,
        .lane = lane,
        .maneuver = MANEUVER_STRAIGHT,  // chosen per vehicle once turning exists
        .progress = 0,
    };
}

// steps from the stop line to the last cell of the exit arm, one cell per step
static int travel_steps(const struct Intersection *intersection, const struct MovingVehicle *moving)
{
    const struct Approach *approaches = intersection->approaches;
    int crossed_lanes;

    if (moving->from == NORTH || moving->from == SOUTH) {
        crossed_lanes = approaches[EAST].lane_count + approaches[WEST].lane_count;
    } else {
        crossed_lanes = approaches[NORTH].lane_count + approaches[SOUTH].lane_count;
    }

    // straight only; a turn gets its own length here (switch on moving->maneuver)
    return LANE_ROWS * crossed_lanes + ARM_ROWS;
}

static void advance_moving(struct Intersection *intersection)
{
    int kept = 0;

    for (int i = 0; i < intersection->moving_count; i++) {
        struct MovingVehicle *moving = &intersection->moving[i];

        moving->progress++;
        if (moving->progress <= travel_steps(intersection, moving)) {
            intersection->moving[kept++] = *moving;
        }
    }
    intersection->moving_count = kept;
}

static void serve_green_approaches(struct Intersection *intersection)
{
    for (int i = 0; i < 4; i++) {
        struct Approach *approach = &intersection->approaches[i];

        if (approach->light != GREEN) {
            continue;
        }

        for (int l = 0; l < approach->lane_count; l++) {
            struct Vehicle served;

            if (remove_vehicle(&approach->lanes[l], &served)) {
                intersection->total_served++;
                intersection->stats.served[i]++;
                intersection->stats.total_wait += intersection->step - served.arrival_step;
                start_moving(intersection, (enum ApproachId)i, l, &served);
            }
        }
    }
}

static void update_lights(struct Intersection *intersection, const struct Config *config)
{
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

        if (!add_vehicle(lane, i + 1, step)) {
            fprintf(stderr, "warning: out of memory, vehicle %d dropped at step %d\n", i + 1, step);
        }
    }
}

static void spawn_random_vehicles(struct Intersection *intersection, const struct Config *config, int step)
{
    for (int i = 0; i < 4; i++) {
        struct Approach *approach = &intersection->approaches[i];

        double roll = (double)rand() / ((double)RAND_MAX + 1.0);  // in [0, 1)

        if (roll >= config->spawn_probability[i]) {
            continue;
        }

        int lane_index = rand() % approach->lane_count;
        int id = intersection->next_vehicle_id++;

        if (!add_vehicle(&approach->lanes[lane_index], id, step)) {
            fprintf(stderr, "warning: out of memory, vehicle %d dropped at step %d\n", id, step);
        }
    }
}

static void update_max_queues(struct Intersection *intersection)
{
    for (int i = 0; i < 4; i++) {
        int length = approach_queue_length(&intersection->approaches[i]);

        if (length > intersection->stats.max_queue[i]) {
            intersection->stats.max_queue[i] = length;
        }
    }
}

void simulation_init(struct Intersection *intersection, const struct Config *config)
{
    for (int i = 0; i < 4; i++) {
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

void simulation_step(struct Intersection *intersection, const struct Config *config)
{
    serve_green_approaches(intersection);
    advance_moving(intersection);
    update_lights(intersection, config);
    intersection->step++;
    spawn_vehicles(intersection, config, intersection->step);
    spawn_random_vehicles(intersection, config, intersection->step);
    update_max_queues(intersection);
}

// continues a simulation whose state was loaded from a save file
void simulation_resume(struct Intersection *intersection, const struct Config *config)
{
    for (int i = 0; i < 4; i++) {
        intersection->approaches[i].lane_count = config->lane_count[i];
    }

    srand((unsigned int)time(NULL));
    simulation_apply_phase(intersection);
}

void simulation_reset(struct Intersection *intersection)
{
    for (int i = 0; i < 4; i++) {
        for (int l = 0; l < MAX_LANES; l++) {
            lane_clear(&intersection->approaches[i].lanes[l]);
        }
    }

    *intersection = (struct Intersection){0};
}