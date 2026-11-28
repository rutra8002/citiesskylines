#include "models.h"
#include "render.h"
#include "scenario.h"
#include "simulation.h"
#include "save.h"
#include <stdio.h>

// loads a scenario or a save file and prepares the intersection
// returns false on error
static bool start_simulation(const char *path, bool must_be_save, struct Config *config, struct Intersection *intersection, const char **message)
{
    *config = (struct Config){0};
    simulation_reset(intersection);  // frees vehicles queued by a previous run

    if (!scenario_load(path, config, intersection)) {
        *message = scenario_last_error();
        return false;
    }
    if (must_be_save && !config->has_saved_state) {
        *message = "this file is a scenario, not a save file";
        return false;
    }

    if (config->has_saved_state) {
        simulation_resume(intersection, config);
    } else {
        simulation_init(intersection, config);
    }
    return true;
}

// returns true when a simulation is ready to run, false when the user quits
static bool run_menu(const char *scenario_path, struct Config *config, struct Intersection *intersection)
{
    const char *message = "";
    char command;

    while (true) {
        render_menu(scenario_path, SAVE_PATH, message);
        render_read_command(&command, -1);
        message = "";

        if (command == 'n') {
            if (start_simulation(scenario_path, false, config, intersection, &message)) {
                return true;
            }
        } else if (command == 'l') {
            if (start_simulation(SAVE_PATH, true, config, intersection, &message)) {
                return true;
            }
        } else if (command == 'q') {
            return false;
        }
    }
}

int main(int argc, char **argv)
{
    const char *scenario_path = "scenario.txt";

    if (argc > 2) {
        fprintf(stderr, "usage: %s [scenario-file]\n", argv[0]);
        return 1;
    }
    if (argc == 2) {
        scenario_path = argv[1];
    }

    struct Config config = {0};
    struct Intersection intersection = {0};

    render_init();

    if (!run_menu(scenario_path, &config, &intersection)) {
        render_shutdown();
        simulation_reset(&intersection);
        return 0;
    }

    char command;
    bool running = false;
    const char *status = "";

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
            status = save_state(SAVE_PATH, &config, &intersection) ? "state saved" : "error: cannot write save file";
        } else if (command == NULLCHAR && running) {
            simulation_step(&intersection, &config);
        }

        render_draw(&intersection, running, status);
    }

    render_shutdown();
    render_summary(&intersection);
    simulation_reset(&intersection);
    return 0;
}