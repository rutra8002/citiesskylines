#include <stdio.h>

#include "models.h"
#include "lane.h"
#include "render.h"
#include "simulation.h"

int main(void)
{
    struct Intersection intersection = {0};
    int next_vehicle_id = 1;
    char command;

    for (int i = 0; i < 4; i++) {
        intersection.approaches[i].road.lane_count = 1;
    }

    for (int i = 0; i < 3; i++) {
        add_vehicle(&intersection.approaches[NORTH].road.lanes[0], next_vehicle_id, intersection.step);
        next_vehicle_id++;
    }

    for (int i = 0; i < 2; i++) {
        add_vehicle(&intersection.approaches[SOUTH].road.lanes[0], next_vehicle_id, intersection.step);
        next_vehicle_id++;
    }

    for (int i = 0; i < 4; i++) {
        add_vehicle(&intersection.approaches[EAST].road.lanes[0], next_vehicle_id, intersection.step);
        next_vehicle_id++;
    }

    add_vehicle(&intersection.approaches[WEST].road.lanes[0], next_vehicle_id, intersection.step);
    next_vehicle_id++;

    simulation_init(&intersection);
    render_draw(&intersection);

    render_prompt();
    while (scanf(" %c", &command) == 1 && command != 'q') {
        if (command == 'n') {
            simulation_step(&intersection);
            render_draw(&intersection);
        } else {
            render_unknown_command();
        }
        render_prompt();
    }
    return 0;
}