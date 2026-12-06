#pragma once

#include "models.h"

int save_state(const char *path, const struct Intersection *intersection);
int save_load(const char *path, const struct Config *config, struct Intersection *intersection, char *error);
