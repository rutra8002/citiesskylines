#pragma once

#include "models.h"

int count_vehicles(const struct Lane *lane);
int add_vehicle(struct Lane *lane, int id, int arrival_step);
int remove_vehicle(struct Lane *lane, struct Vehicle *removed);
int approach_queue_length(const struct Approach *approach);
void lane_clear(struct Lane *lane);