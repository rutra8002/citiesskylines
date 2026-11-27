#pragma once

#include "models.h"

#define NULLCHAR '\0'  // returned by render_read_command when no key was pressed before the timeout

void render_init(void);
void render_shutdown(void);

void render_menu(const char *scenario_path, const char *save_path, const char *error_message);
void render_draw(const struct Intersection *intersection, bool running, const char *status);
void render_read_command(char *command, int timeout_ms);  // timeout_ms < 0 blocks until a key is pressed

void render_summary(const struct Intersection *intersection);