#pragma once

#define TICK_MS 500
#define ERROR_SIZE 200  // longest error message kept, in characters

#define DEFAULT_LIGHT_DURATION 10
#define MAX_LIGHT_DURATION 100
#define MIN_LANES 1
#define MAX_LANES 10
#define MAX_EVENTS 1000
#define APPROACH_COUNT 4
#define MAX_RELEASED (APPROACH_COUNT * MAX_LANES)
#define MANEUVER_COUNT 3

// format widths are one less than the buffers they fill, leaving room for '\0'
#define NAME_SIZE 16
#define NAME_SCAN "%15[a-z]"      // width = NAME_SIZE - 1
#define NAME_TOKEN_SCAN "%15s"    // width = NAME_SIZE - 1
#define KEY_SIZE 32
#define KEY_SCAN "%31[a-z_]"      // width = KEY_SIZE - 1

enum ApproachId { NORTH, SOUTH, EAST, WEST };

enum LightState { RED, GREEN };

// two mutually exclusive phases: north-south and east-west
enum Phase { PHASE_NS, PHASE_EW };

enum Maneuver { MANEUVER_LEFT, MANEUVER_STRAIGHT, MANEUVER_RIGHT };

extern const char *const approach_names[APPROACH_COUNT];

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
    int lane_count[APPROACH_COUNT];
    int light_duration;
    struct ScenarioEvent events[MAX_EVENTS];
    int event_count;
    double spawn_probability[APPROACH_COUNT];
};

int approach_from_name(const char *name);
int is_blank(const char *line);
enum Maneuver random_maneuver();

struct Stats {
    int served[APPROACH_COUNT];
    long total_wait;
    int max_queue[APPROACH_COUNT];
};

// vehicle that passed the stop line
struct Released {
    enum ApproachId approach;
    int lane;
    struct Vehicle vehicle;
};

struct Intersection {
    struct Approach approaches[APPROACH_COUNT];
    int step;
    int total_served;
    enum Phase phase;
    int phase_timer;
    int next_vehicle_id;            // id for the next randomly generated vehicle
    struct Stats stats;
    struct Released released[MAX_RELEASED];  // vehicles that passed the stop line in the last step
    int released_count;
};