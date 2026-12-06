#include "files.h"

#include <stdio.h>
#include <sys/stat.h>

void files_init()
{
    mkdir(SCENARIO_DIR, 0777);
    mkdir(SAVE_DIR, 0777);
}

void build_file_path(char *path, size_t size, const char *dir, const char *name)
{
    snprintf(path, size, "%s/%s", dir, name);
}
