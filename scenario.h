#pragma once

#include "models.h"

int scenario_load(const char *path, struct Config *config, struct Intersection *state);

const char *scenario_last_error();