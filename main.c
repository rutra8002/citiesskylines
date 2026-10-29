#include <stdio.h>

#define MAX_QUEUE_SIZE 64
#define GREEN_DURATION 10  /* simulation steps */

enum ApproachId { NORTH, SOUTH, EAST, WEST };

enum LightState { RED, GREEN };

struct Vehicle {
    int id;
    int arrival_step;
};

struct Queue {
    struct Vehicle vehicles[MAX_QUEUE_SIZE];
};

struct Approach {
    struct Queue queue;
    enum LightState light;
};

struct Intersection {
    struct Approach approaches[4];
    int step;
    int served_count;
};

int main(void)
{
    struct Intersection intersection;

    return 0;
}