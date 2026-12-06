#pragma once

#include <stddef.h>

#define SCENARIO_DIR "scenarios"
#define SAVE_DIR "saves"

#define FILE_NAME_SIZE 64
#define FILE_PATH_SIZE 256
#define FILE_PATH_SIZE_WITH_SAFE_PAD 300

#define DEFAULT_SCENARIO_NAME "scenario.txt"
#define DEFAULT_SAVE_NAME "save.txt"

// creates the scenarios and saves folders when they are missing
void files_init();

// makes a folder and a file name into a path
void build_file_path(char *path, size_t size, const char *dir, const char *name);
