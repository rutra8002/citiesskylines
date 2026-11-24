#include "lane.h"

int count_vehicles(const struct Lane *lane)
{
    return lane->count;
}
int add_vehicle(struct Lane *lane, int id, int arrival_step)
{
    if (lane->count >= MAX_LANE_CAPACITY) {
        return 0;
    }

    lane->vehicles[lane->count].id = id;
    lane->vehicles[lane->count].arrival_step = arrival_step;
    lane->count++;

    return 1;
}

int remove_vehicle(struct Lane *lane, struct Vehicle *removed)
{
    if (lane->count == 0) {
        return 0;
    }

    *removed = lane->vehicles[0];

    for (int i = 1; i < lane->count; i++) {
        lane->vehicles[i - 1] = lane->vehicles[i];
    }
    lane->count--;

    return 1;
}

int approach_queue_length(const struct Approach *approach)
{
    int sum = 0;

    for (int l = 0; l < approach->lane_count; l++) {
        sum += count_vehicles(&approach->lanes[l]);
    }
    return sum;
}