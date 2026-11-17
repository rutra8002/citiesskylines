#pragma once

#include "models.h"

void simulation_init(struct Intersection *intersection);
void simulation_step(struct Intersection *intersection);

int validate_lane_counts(const int counts[4]);