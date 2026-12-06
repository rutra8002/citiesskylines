#pragma once

#include <stddef.h>

#define SCENARIO_DIR "scenarios"          // directory for scenario files
#define SAVE_DIR "saves"                  // directory for save files

#define FILE_NAME_SIZE 64    // characters including '\0'
#define FILE_PATH_SIZE 256   // characters including '\0'
#define MESSAGE_SIZE 300     // characters including '\0'

#define DEFAULT_SCENARIO_NAME "scenario.txt" // used when none is given
#define DEFAULT_SAVE_NAME "save.txt"         // used when none is given

// creates the scenarios and saves folders when they are missing
void files_init();

// makes a folder and a file name into a path
void build_file_path(char *path, size_t size, const char *dir, const char *name);
