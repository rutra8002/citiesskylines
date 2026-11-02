#include "models.h"
#include "lane.h"
#include "render.h"

int main(void)
{
    struct Intersection intersection = {0};
    int next_vehicle_id = 1;

    intersection.step = 0;
    intersection.total_served = 0;

    for (int i = 0; i < 4; i++) {
        intersection.approaches[i].road.lane_count = 1;
    }

    for (int i = 0; i < 3; i++) {
        intersection.approaches[NORTH].road.lanes[0] =
            add_vehicle(intersection.approaches[NORTH].road.lanes[0], next_vehicle_id, intersection.step);
        next_vehicle_id++;
    }

    for (int i = 0; i < 2; i++) {
        intersection.approaches[SOUTH].road.lanes[0] =
            add_vehicle(intersection.approaches[SOUTH].road.lanes[0], next_vehicle_id, intersection.step);
        next_vehicle_id++;
    }

    for (int i = 0; i < 4; i++) {
        intersection.approaches[EAST].road.lanes[0] =
            add_vehicle(intersection.approaches[EAST].road.lanes[0], next_vehicle_id, intersection.step);
        next_vehicle_id++;
    }

    intersection.approaches[WEST].road.lanes[0] =
        add_vehicle(intersection.approaches[WEST].road.lanes[0], next_vehicle_id, intersection.step);
    next_vehicle_id++;

    intersection.approaches[NORTH].light = GREEN;
    intersection.approaches[SOUTH].light = GREEN;

    draw_intersection(intersection);

    return 0;
}