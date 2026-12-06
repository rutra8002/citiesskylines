#include "lane.h"

#include <stdlib.h>

int count_vehicles(const struct Lane *lane)
{
    return lane->count;
}

bool lane_front(const struct Lane *lane, struct Vehicle *front)
{
    if (lane->head == NULL) {
        return false;
    }
    *front = lane->head->vehicle;
    return true;
}

bool add_vehicle(struct Lane *lane, int id, int arrival_step, bool privileged, enum Maneuver maneuver)
{
    struct VehicleNode *node = malloc(sizeof *node);

    if (node == NULL) {
        return false;
    }

    node->vehicle.id = id;
    node->vehicle.arrival_step = arrival_step;
    node->vehicle.privileged = privileged;
    node->vehicle.maneuver = maneuver;
    node->next = NULL;

    if (lane->tail != NULL) {
        lane->tail->next = node;
    } else {
        lane->head = node;
    }
    lane->tail = node;
    lane->count++;

    return true;
}

bool remove_vehicle(struct Lane *lane, struct Vehicle *removed)
{
    struct VehicleNode *node = lane->head;

    if (node == NULL) {
        return false;
    }

    *removed = node->vehicle;

    lane->head = node->next;
    if (lane->head == NULL) {
        lane->tail = NULL;
    }
    lane->count--;
    free(node);

    return true;
}

void lane_clear(struct Lane *lane)
{
    while (lane->head != NULL) {
        struct VehicleNode *next = lane->head->next;

        free(lane->head);
        lane->head = next;
    }

    lane->tail = NULL;
    lane->count = 0;
}

int approach_queue_length(const struct Approach *approach)
{
    int sum = 0;

    for (int l = 0; l < approach->lane_count; l++) {
        sum += count_vehicles(&approach->lanes[l]);
    }
    return sum;
}

bool approach_has_privileged(const struct Approach *approach)
{
    for (int l = 0; l < approach->lane_count; l++) {
        for (const struct VehicleNode *node = approach->lanes[l].head; node != NULL; node = node->next) {
            if (node->vehicle.privileged) {
                return true;
            }
        }
    }
    return false;
}