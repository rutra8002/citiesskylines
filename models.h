#pragma once

#define TICK_MS 500

#define DEFAULT_LIGHT_DURATION 10
#define MAX_LIGHT_DURATION 100
#define MIN_LANES 1
#define MAX_LANES 10
#define MAX_EVENTS 1000
#define MAX_RELEASED (4 * MAX_LANES)

enum ApproachId { NORTH, SOUTH, EAST, WEST };

enum LightState { RED, GREEN };

enum Phase { PHASE_NS, PHASE_EW };  // fore gren light

enum Maneuver { MANEUVER_LEFT, MANEUVER_STRAIGHT, MANEUVER_RIGHT };

extern const char *const approach_names[4];

struct Vehicle {
    int id;
    int arrival_step;
    bool privileged;
    enum Maneuver maneuver;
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
    bool privileged;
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
enum Maneuver random_maneuver(void);

struct Stats {
    int served[4];
    long total_wait;
    int max_queue[4];
};

// vehicle that passed the stop line
struct Released {
    enum ApproachId approach;
    int lane;
    struct Vehicle vehicle;
};

struct Intersection {
    struct Approach approaches[4];
    int step;
    int total_served;
    enum Phase phase;
    int phase_timer;
    int next_vehicle_id;            // id for the next randomly generated vehicle
    struct Stats stats;
    struct Released released[MAX_RELEASED];  // vehicles that passed the stop line in the last step
    int released_count;
};