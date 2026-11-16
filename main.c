#include "models.h"
#include "lane.h"
#include "render.h"
#include "simulation.h"

#ifdef _WIN32
#include <windows.h>
#endif

int main(void)
{
    #ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
    #endif

    struct Intersection intersection = {0};
    int next_vehicle_id = 1;
    char command;

    for (int i = 0; i < 4; i++) {
        intersection.approaches[i].lane_count = 2;
    }

    for (int i = 0; i < 3; i++) {
        add_vehicle(&intersection.approaches[NORTH].lanes[0], next_vehicle_id, intersection.step);
        add_vehicle(&intersection.approaches[NORTH].lanes[1], next_vehicle_id, intersection.step);
        next_vehicle_id++;
    }

    for (int i = 0; i < 2; i++) {
        add_vehicle(&intersection.approaches[SOUTH].lanes[0], next_vehicle_id, intersection.step);
        next_vehicle_id++;
    }

    for (int i = 0; i < 4; i++) {
        add_vehicle(&intersection.approaches[EAST].lanes[0], next_vehicle_id, intersection.step);
        next_vehicle_id++;
    }

    add_vehicle(&intersection.approaches[WEST].lanes[0], next_vehicle_id, intersection.step);
    next_vehicle_id++;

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