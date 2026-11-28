#pragma once

#define TICK_MS 500

#define DEFAULT_LIGHT_DURATION 10
#define MAX_LIGHT_DURATION 100
#define MIN_LANES 1
#define MAX_LANES 3
#define MAX_EVENTS 1000

enum ApproachId { NORTH, SOUTH, EAST, WEST };

enum LightState { RED, GREEN };

enum Phase { PHASE_NS, PHASE_EW };  // fore gren light

extern const char *const approach_names[4];

struct Vehicle {
    int id;
    int arrival_step;
};

struct VehicleNode {
    struct Vehicle vehicle;
    struct VehicleNode *next;
};

struct Lane {
    struct VehicleNode *head;
    struct VehicleNode *tail;
    int count;
};

struct Approach {
    struct Lane lanes[MAX_LANES];
    int lane_count;
    enum LightState light;
};

struct ScenarioEvent {
    int step;
    enum ApproachId approach;
    int lane;  // starts from 0
};

struct Config {
    int lane_count[4];
    int light_duration;
    struct ScenarioEvent events[MAX_EVENTS];
    int event_count;
    unsigned int seed;
    double spawn_probability[4];
    bool has_saved_state;            // set when the loaded file contained save-state lines
};

struct Stats {
    int served[4];
    long total_wait;
    int max_queue[4];
};

struct Intersection {
    struct Approach approaches[4];
    int step;
    int total_served;
    enum Phase phase;
    int phase_timer;
    int next_vehicle_id;            // id for the next randomly generated vehicle
    long rand_calls;                // rand() calls made so far, replayed after loading a save
    struct Stats stats;
};