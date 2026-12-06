#pragma once

#define TICK_MS 500                 // milliseconds between animation steps in auto mode
#define ERROR_SIZE 200              // longest error message kept, in characters
#define LINE_SIZE 100               // longest line read from a scenario or save file, in characters

#define DEFAULT_LIGHT_DURATION 10   // default simulation steps per green phase
#define MAX_LIGHT_DURATION 100      // max simulation steps per green phase
#define MIN_LANES 1                 // min lanes per approach
#define MAX_LANES 10                // max lanes per approach
#define MAX_EVENTS 1000             // scenario events kept in memory
#define APPROACH_COUNT 4            // north, south, east, west
#define MANEUVER_COUNT 3            // left, straight, right

// format widths are one less than the buffers they fill, leaving room for '\0'
#define NAME_SIZE 16              // characters including '\0'
#define NAME_SCAN "%15[a-z]"      // width = NAME_SIZE - 1
#define NAME_TOKEN_SCAN "%15s"    // width = NAME_SIZE - 1
#define KEY_SIZE 32               // characters including '\0'
#define KEY_SCAN "%31[a-z_]"      // width = KEY_SIZE - 1

enum ApproachId { NORTH, SOUTH, EAST, WEST };

enum LightState { RED, GREEN };

// two mutually exclusive phases: north-south and east-west
enum Phase { PHASE_NS, PHASE_EW };

enum Maneuver { MANEUVER_LEFT, MANEUVER_STRAIGHT, MANEUVER_RIGHT };

extern const char* const approach_names[APPROACH_COUNT];

struct Vehicle {
    int id;
    int arrival_step;               // simulation step at which the car joined its lane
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
    int lane_count[APPROACH_COUNT];             // lanes per approach
    int light_duration;                         // simulation steps per green phase
    struct ScenarioEvent events[MAX_EVENTS];
    int event_count;
    double spawn_probability[APPROACH_COUNT];   // chance of a random car per step, 0.0-1.0
};

int approach_from_name(const char* name);
bool is_blank(const char* line);
enum Maneuver random_maneuver();

struct Stats {
    int served[APPROACH_COUNT];
    long total_wait;
    int max_queue[APPROACH_COUNT];
};

struct Intersection {
    struct Approach approaches[APPROACH_COUNT];
    int step;                       // simulation steps since start
    int total_served;
    enum Phase phase;
    int phase_timer;                // simulation steps elapsed in the current phase
    int next_vehicle_id;            // id for the next randomly generated vehicle
    struct Stats stats;
};