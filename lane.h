#pragma once

#include "models.h"

int count_vehicles(struct Lane lane);
struct Lane add_vehicle(struct Lane lane, int id, int arrival_step);
