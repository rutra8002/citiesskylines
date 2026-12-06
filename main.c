#include "ui/animation.h"
#include "files.h"
#include "models.h"
#include "render.h"
#include "scenario.h"
#include "simulation.h"
#include "save.h"
#include <stdio.h>

// empty input falls back to the fallback
static void set_name(char *name, size_t size, const char* input, const char* fallback)
{
    snprintf(name, size, "%s", input[0] == '\0' ? fallback : input);
}

// loads the scenario and starts a fresh simulation, if error it falses
static bool start_simulation(const char *scenario_path, struct Config *config, struct Intersection *intersection, const char **message, char *error)
{
    *config = (struct Config){0};
    simulation_reset(intersection);  // frees vehicles queued by a previous run

    if (!scenario_load(scenario_path, config, error)) {
        *message = error;
        return false;
    }

    simulation_init(intersection, config);
    return true;
}

// loads a save into a tempstate, so broken save doesnt destroy the running simulation
static bool load_save(const char *save_path, const struct Config *config, struct Intersection *intersection, struct Animation *animation, char *error)
{
    struct Intersection loaded = {0};

    if (!save_load(save_path, config, &loaded, error)) {
        simulation_reset(&loaded);  // free cars read before the error
        return false;
    }

    simulation_reset(intersection);
    *intersection = loaded;
    simulation_resume(intersection, config);
    animation_reset(animation);
    return true;
}

// asks for a save file name and builds its path, false when cancelled
static bool ask_save_path(char *save_path, char *input, int input_size)
{
    char prompt[FILE_PATH_SIZE_WITH_SAFE_PAD];
    char name[FILE_NAME_SIZE];

    snprintf(prompt, sizeof(prompt), "save file [%s]: ", DEFAULT_SAVE_NAME);

    if (!render_read_line_at_bottom(prompt, input, input_size)) {
        return false;
    }

    set_name(name, sizeof(name), input, DEFAULT_SAVE_NAME);
    build_file_path(save_path, FILE_PATH_SIZE, SAVE_DIR, name);
    return true;
}

// asks for the scenario name, returns false when the user quits
static bool run_menu(struct Config *config, struct Intersection *intersection)
{
    const char *message = "";
    char error[ERROR_SIZE];
    char input[FILE_NAME_SIZE];
    char prompt[FILE_PATH_SIZE_WITH_SAFE_PAD];
    char scenario_path[FILE_PATH_SIZE];
    char scenario[FILE_NAME_SIZE];

    snprintf(prompt, sizeof(prompt), "scenario file [%s]: ", DEFAULT_SCENARIO_NAME);

    while (true) {
        render_menu(message);

        if (!render_read_line(MENU_INPUT_ROW, MENU_INDENT, prompt, input, sizeof(input))) {
            return false;
        }

        set_name(scenario, sizeof(scenario), input, DEFAULT_SCENARIO_NAME);
        build_file_path(scenario_path, sizeof(scenario_path), SCENARIO_DIR, scenario);

        if (start_simulation(scenario_path, config, intersection, &message, error)) {
            return true;
        }
    }
}

static void step(struct Intersection *intersection, const struct Config *config, struct Animation *animation)
{
    simulation_step(intersection, config, animation);
    animation_update(animation, intersection);
}

int main()
{
    struct Config config = {0};
    struct Intersection intersection = {0};
    struct Animation animation = {0};

    files_init();
    render_init();

    if (!run_menu(&config, &intersection)) {
        render_shutdown();
        simulation_reset(&intersection);
        return 0;
    }

    char command;
    bool running = false;
    char status[FILE_PATH_SIZE_WITH_SAFE_PAD] = "";
    char save_path[FILE_PATH_SIZE];
    char input[FILE_NAME_SIZE];
    char error[ERROR_SIZE];

    animation_reset(&animation);
    render_draw(&intersection, &animation, running, status);

    while (true) {
        render_read_command(&command, running ? TICK_MS : -1);

        if (command != NULLCHAR) {
            status[0] = '\0';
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
            if (ask_save_path(save_path, input, sizeof(input))) {
                if (save_state(save_path, &intersection)) {
                    snprintf(status, sizeof(status), "state saved to %s", save_path);
                } else {
                    snprintf(status, sizeof(status), "error: cannot write save file '%s'", save_path);
                }
            }
        } else if (command == 'l') {
            running = false;

            if (ask_save_path(save_path, input, sizeof(input))) {
                if (load_save(save_path, &config, &intersection, &animation, error)) {
                    snprintf(status, sizeof(status), "state loaded from %s", save_path);
                } else {
                    snprintf(status, sizeof(status), "%s", error);
                }
            }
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