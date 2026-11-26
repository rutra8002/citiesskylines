#include "models.h"
#include "render.h"
#include "scenario.h"
#include "simulation.h"

#include <stdio.h>


int main(int argc, char **argv)
{
    const char* scenario_path = "scenario.txt";

    if (argc > 2) {
        fprintf(stderr, "usage: %s [scenario-file]\n", argv[0]);
        return 1;
    }
    if (argc == 2) {
        scenario_path = argv[1];
    }

    struct Config config = {0};
    struct Intersection intersection = {0};

    char command;

    if (!scenario_load(scenario_path, &config)) {
        return 1;
    }

    simulation_init(&intersection, &config);

    render_init();
    render_draw(&intersection);

    while (true) {
        render_read_command(&command);
        if (command == 'n') {
            simulation_step(&intersection, &config);
            render_draw(&intersection);
        }
        if (command == 'q') {
            break;
        }
    }

    render_shutdown();
    render_summary(&intersection);
    return 0;
}