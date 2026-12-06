#pragma once

#include "ui/animation.h"
#include "models.h"

#define NULLCHAR '\0'  // returned when no key was pressed

#define PAIR_GREEN 1
#define PAIR_RED   2
#define PAIR_EMERGENCY 3

#define MENU_INPUT_ROW 3
#define MENU_MESSAGE_ROW 5
#define MENU_INDENT 2

#define EMERGENCY_ATTR (COLOR_PAIR(PAIR_EMERGENCY) | A_REVERSE | A_BOLD)

void render_init();
void render_shutdown();

void render_menu(const char *error_message);
void render_draw(const struct Intersection *intersection, const struct Animation *animation, bool running, const char *status);
void render_read_command(char *command, int timeout_ms);  // timeout_ms < 0 blocks until a key is pressed
bool render_read_line(int row, int col, const char *prompt, char *buffer, int size);  // false when cancelled
bool render_read_line_at_bottom(const char *prompt, char *buffer, int size);

void render_summary(const struct Intersection *intersection);