#pragma once

#include "models.h"

#define SAVE_PATH "save.txt"

int save_state(const char *path, const struct Intersection *intersection);
int load_state(const char *path, const struct Config *config, struct Intersection *intersection);