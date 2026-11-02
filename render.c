#include <stdio.h>
#include "render.h"
#include "lane.h"

void draw_approach(char letter, struct Approach approach)
{
    int count = count_vehicles(approach.road.lanes[0]);

    printf("%c ", letter);

    if (approach.light == GREEN) {
        printf("GREEN");
    } else {
        printf("RED  ");
    }

    printf("  queue: %2d  ", count); // 2 means at least width of 2 chars

    for (int i = 0; i < count; i++) {
        printf("o");
    }

    printf("\n");
}

void draw_intersection(struct Intersection intersection)
{
    printf("step: %d  served: %d\n\n", intersection.step, intersection.total_served);

    draw_approach('N', intersection.approaches[NORTH]);
    draw_approach('W', intersection.approaches[WEST]);
    draw_approach('S', intersection.approaches[SOUTH]);
    draw_approach('E', intersection.approaches[EAST]);
}