#pragma once

#define TICK_MS 500

#define DEFAULT_LIGHT_DURATION 10
#define MAX_LIGHT_DURATION 100
#define MIN_LANES 1
#define MAX_LANES 3
#define MAX_EVENTS 1000

#define LANE_ROWS 2
#define ARM_ROWS 10

#define MAX_TRAVEL_STEPS (LANE_ROWS * 2 * MAX_LANES + ARM_ROWS + 1)
#define MAX_MOVING (4 * MAX_LANES * MAX_TRAVEL_STEPS)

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

enum Maneuver { MANEUVER_STRAIGHT };  // later: MANEUVER_LEFT, MANEUVER_RIGHT

struct MovingVehicle {
    struct Vehicle vehicle;
    enum ApproachId from;
    int lane;               // starts from 0
    enum Maneuver maneuver;
    int progress;
};

enum ApproachId approach_destination(enum ApproachId from, enum Maneuver maneuver);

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
    double spawn_probability[4];
};

int approach_from_name(const char *name);
int is_blank(const char *line);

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
    struct Stats stats;
    struct MovingVehicle moving[MAX_MOVING];
    int moving_count;
};