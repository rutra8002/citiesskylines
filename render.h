#pragma once

#include "models.h"

void render_draw(const struct Intersection *intersection);
int render_read_command(char *command);
void render_unknown_command(void);

void render_summary(const struct Intersection *intersection);

void render_lane_count_error(int approach, int value);