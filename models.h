#pragma once

#define LIGHT_DURATION 10  // simulation steps
#define MAX_LANE_CAPACITY 64
#define MAX_LANES 3

enum ApproachId { NORTH, SOUTH, EAST, WEST };

enum LightState { RED, GREEN };

enum Phase { PHASE_NS, PHASE_EW };  // fore gren light

struct Vehicle {
    int id;
    int arrival_step;
};


struct Lane {
    struct Vehicle vehicles[MAX_LANE_CAPACITY];
    int count;
};

struct Road {
    struct Lane lanes[MAX_LANES];
    int lane_count;
};

struct Approach {
    struct Road road;
    enum LightState light;
};

struct Intersection {
    struct Approach approaches[4];
    int step;
    int total_served;
    enum Phase phase;
    int phase_timer;
};