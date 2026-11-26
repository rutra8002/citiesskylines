#pragma once

#include "models.h"

void render_init(void);
void render_shutdown(void);

void render_draw(const struct Intersection *intersection);
void render_read_command(char *command);

void render_summary(const struct Intersection *intersection);

void render_lane_count_error(int approach, int value);