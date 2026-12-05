#pragma once

#include "models.h"

struct Animation;  // crossing model, defined in ui/animation.h

void simulation_init(struct Intersection *intersection, const struct Config *config);
void simulation_step(struct Intersection *intersection, const struct Config *config, struct Animation *animation);
void simulation_resume(struct Intersection *intersection, const struct Config *config);

void simulation_reset(struct Intersection *intersection);
void simulation_apply_phase(struct Intersection *intersection);
