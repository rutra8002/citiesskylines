#include "lane.h"

int count_vehicles(struct Lane lane)
{
    return lane.count;
}

struct Lane add_vehicle(struct Lane lane, int id, int arrival_step)
{
    if (lane.count < MAX_LANE_CAPACITY) {
        lane.vehicles[lane.count].id = id;
        lane.vehicles[lane.count].arrival_step = arrival_step;
        lane.count++;
    }

    return lane;
}
