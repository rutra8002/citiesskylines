#pragma once

#include "models.h"

#define SAVE_PATH "save.txt"

int save_state(const char *path, const struct Config *config, const struct Intersection *intersection);