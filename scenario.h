#pragma once

#include "models.h"

int scenario_load(const char *path, struct Config *config);

const char *scenario_last_error(void);