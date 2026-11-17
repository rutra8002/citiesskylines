#include "models.h"
#include "render.h"
#include "scenario.h"
#include "simulation.h"

#include <stdio.h>

#ifdef _WIN32
#include <windows.h>
#endif

int main(int argc, char **argv)
{
    const char *scenario_path;

    if (argc > 1) {
        scenario_path = argv[1];
    } else {
        scenario_path = "scenario.txt";
    }

    struct Intersection intersection = {0};

    char command;

    #ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
    #endif

    if (argc > 2) {
        fprintf(stderr, "usage: %s [scenario-file]\n", argv[0]);
        return 1;
    }

    scenario_load(scenario_path, &intersection);

    simulation_init(&intersection);
    render_draw(&intersection);

    while (render_read_command(&command) && command != 'q') {
        if (command == 'n') {
            simulation_step(&intersection);
            render_draw(&intersection);
        } else {
            render_unknown_command();
        }
    }
    render_summary(&intersection);
    return 0;
}