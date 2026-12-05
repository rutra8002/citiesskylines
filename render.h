#pragma once

#include "ui/animation.h"
#include "models.h"

#define NULLCHAR '\0'  // returned when no key was pressed

#define PAIR_GREEN 1
#define PAIR_RED   2
#define PAIR_EMERGENCY 3

// inverse video works even on monochrome terminals, color/bold are a bonus
#define EMERGENCY_ATTR (COLOR_PAIR(PAIR_EMERGENCY) | A_REVERSE | A_BOLD)

void render_init(void);
void render_shutdown(void);

void render_menu(const char *scenario_path, const char *save_path, const char *error_message);
void render_draw(const struct Intersection *intersection, const struct Animation *animation, bool running, const char *status);
void render_read_command(char *command, int timeout_ms);  // timeout_ms < 0 blocks until a key is pressed

void render_summary(const struct Intersection *intersection);