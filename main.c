#include "ui/animation.h"
#include "models.h"
#include "render.h"
#include "scenario.h"
#include "simulation.h"
#include "save.h"
#include <stdio.h>

// loads the scenario, and the saved state on top of it when from_save is set
// returns false on error
static bool start_simulation(const char *scenario_path, bool from_save, struct Config *config, struct Intersection *intersection, const char **message, char *error)
{
    *config = (struct Config){0};
    simulation_reset(intersection);  // frees vehicles queued by a previous run

    if (!scenario_load(scenario_path, config, error)) {
        *message = error;
        return false;
    }

    if (from_save) {
        if (!save_load(SAVE_PATH, config, intersection, error)) {
            *message = error;
            return false;
        }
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
    char error[ERROR_SIZE];
    char command;

    while (true) {
        render_menu(scenario_path, SAVE_PATH, message);
        render_read_command(&command, -1);
        message = "";

        if (command == 'n') {
            if (start_simulation(scenario_path, false, config, intersection, &message, error)) {
                return true;
            }
        } else if (command == 'l') {
            if (start_simulation(scenario_path, true, config, intersection, &message, error)) {
                return true;
            }
        } else if (command == 'q') {
            return false;
        }
    }
}

static void step(struct Intersection *intersection, const struct Config *config, struct Animation *animation)
{
    simulation_step(intersection, config, animation);
    animation_update(animation, intersection);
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
    struct Animation animation = {0};

    render_init();

    if (!run_menu(scenario_path, &config, &intersection)) {
        render_shutdown();
        simulation_reset(&intersection);
        return 0;
    }

    char command;
    bool running = false;
    const char *status = "";

    animation_reset(&animation);
    render_draw(&intersection, &animation, running, status);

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
            step(&intersection, &config, &animation);
        } else if (command == 's') {
            status = save_state(SAVE_PATH, &intersection) ? "state saved" : "error: cannot write save file";
        } else if (command == NULLCHAR && running) {
            step(&intersection, &config, &animation);
        }

        render_draw(&intersection, &animation, running, status);
    }

    render_shutdown();
    render_summary(&intersection);
    simulation_reset(&intersection);
    return 0;
}