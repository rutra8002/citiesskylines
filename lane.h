#pragma once

#include "models.h"

int count_vehicles(const struct Lane *lane);
bool lane_front(const struct Lane *lane, struct Vehicle *front);
bool add_vehicle(struct Lane *lane, int id, int arrival_step, bool privileged, enum Maneuver maneuver);
bool remove_vehicle(struct Lane *lane, struct Vehicle *removed);
int approach_queue_length(const struct Approach *approach);
void lane_clear(struct Lane *lane);
bool approach_has_privileged(const struct Approach *approach);