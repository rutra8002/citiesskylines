#include "models.h"
#include "render.h"
#include "scenario.h"
#include "simulation.h"
#include "save.h"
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
    bool running = false;
    const char *status = "";

    if (!scenario_load(scenario_path, &config)) {
        return 1;
    }

    simulation_init(&intersection, &config);

    render_init();
    render_draw(&intersection, running, status);

    while (true) {
        render_read_command(&command, running ? TICK_MS : -1);

        if (command != NULLCHAR) {
            status = "";
        }

        if (command == 'q') {
            break;
        }

        if (command == 'a') {
            running = true;
        } else if (command == 'p') {
            running = false;
        } else if (command == 'n') {
            running = false;
            simulation_step(&intersection, &config);
        } else if (command == 's') {
            status = save_state(SAVE_PATH, &intersection) ? "state saved" : "error: cannot write save file";
        } else if (command == 'l') {
            running = false;
            status = load_state(SAVE_PATH, &config, &intersection) ? "state loaded" : "error: cannot load save file";
        } else if (command == NULLCHAR && running) {
            simulation_step(&intersection, &config);
        }

        render_draw(&intersection, running, status);
    }

    render_shutdown();
    render_summary(&intersection);
    return 0;
}