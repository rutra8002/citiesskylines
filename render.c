#include <stdio.h>
#include <curses.h>
#include <stdlib.h>
#include "render.h"
#include "ui/animation_render.h"
#include "lane.h"
#include "ui/layout.h"

#define HEADER_ROWS 3   // title, step line, blank line
#define LEGEND_ROWS 4   // one line per approach
#define TITLE_ROW 0
#define STEP_ROW 1
#define LEGEND_INDENT 4
#define LEGEND_GAP 1
#define INFO_GAP 2
#define QUEUE_GAP 1     // space left between a queue and cars waiting at the stop line
#define MENU_FIRST_ROW 2
#define MENU_INDENT 2
#define MENU_ERROR_ROW 6

static void put(int x, int y, chtype ch)
{
    mvaddch(y, x, ch);
}

static void draw_hline(int x, int y, int length, chtype ch)
{
    mvhline(y, x, ch, length);
}

static void draw_vline(int x, int y, int length, chtype ch)
{
    mvvline(y, x, ch, length);
}

static struct IntersectionBox compute_intersection_box(const struct Intersection *intersection)
{
    int north = intersection->approaches[NORTH].lane_count;
    int south = intersection->approaches[SOUTH].lane_count;
    int east  = intersection->approaches[EAST].lane_count;
    int west  = intersection->approaches[WEST].lane_count;
    struct IntersectionBox box;

    box.top    = HEADER_ROWS + ARM_ROWS;
    box.bottom = box.top + LANE_ROWS * (east + west);

    box.left  = COLS / 2 - LANE_COLS * north;
    box.right = COLS / 2 + LANE_COLS * south;

    return box;
}

static void draw_road(const struct IntersectionBox *box)
{
    int arm_top = box->top - ARM_ROWS;
    int arm_bottom = box->bottom + ARM_ROWS;
    int arm_left = box->left - ARM_COLS;
    int arm_right = box->right + ARM_COLS;

    // walls of the vertical road, interrupted by the horizontal road
    draw_vline(box->left, arm_top, box->top - arm_top + 1, ACS_VLINE);
    draw_vline(box->right, arm_top, box->top - arm_top + 1, ACS_VLINE);
    draw_vline(box->left, box->bottom, arm_bottom - box->bottom + 1, ACS_VLINE);
    draw_vline(box->right, box->bottom, arm_bottom - box->bottom + 1, ACS_VLINE);

    // walls of the horizontal road, interrupted by the vertical road
    draw_hline(arm_left, box->top, ARM_COLS, ACS_HLINE);
    draw_hline(box->right + 1, box->top, ARM_COLS, ACS_HLINE);
    draw_hline(arm_left, box->bottom, ARM_COLS, ACS_HLINE);
    draw_hline(box->right + 1, box->bottom, ARM_COLS, ACS_HLINE);

    // close off the far ends of the four arms
    draw_vline(arm_left, box->top, box->bottom - box->top + 1, ACS_VLINE);
    draw_vline(arm_right, box->top, box->bottom - box->top + 1, ACS_VLINE);
    draw_hline(box->left + 1, arm_top, box->right - box->left - 1, ACS_HLINE);
    draw_hline(box->left + 1, arm_bottom, box->right - box->left - 1, ACS_HLINE);

    // far corners of the vertical road
    put(box->left, arm_top, ACS_ULCORNER);
    put(box->right, arm_top, ACS_URCORNER);
    put(box->left, arm_bottom, ACS_LLCORNER);
    put(box->right, arm_bottom, ACS_LRCORNER);

    // far corners of the horizontal road
    put(arm_left, box->top, ACS_ULCORNER);
    put(arm_left, box->bottom, ACS_LLCORNER);
    put(arm_right, box->top, ACS_URCORNER);
    put(arm_right, box->bottom, ACS_LRCORNER);

    // where the arms meet the intersection
    put(box->left, box->top, ACS_LRCORNER);
    put(box->right, box->top, ACS_LLCORNER);
    put(box->left, box->bottom, ACS_URCORNER);
    put(box->right, box->bottom, ACS_ULCORNER);
}


static void draw_lane_lines(const struct IntersectionBox *box, const struct Intersection *intersection)
{
    int arm_top = box->top - ARM_ROWS;
    int arm_bottom = box->bottom + ARM_ROWS;
    int arm_left = box->left - ARM_COLS;
    int arm_right = box->right + ARM_COLS;

    int north = intersection->approaches[NORTH].lane_count;
    int south = intersection->approaches[SOUTH].lane_count;
    int east = intersection->approaches[EAST].lane_count;
    int west = intersection->approaches[WEST].lane_count;

    for (int k = 1; k < north + south; k++) {
        int x = box->left + LANE_COLS * k;
        chtype symbol;

        if (k == north) {
            symbol = ACS_VLINE | A_BOLD;
        } else {
            symbol = '|';
        }

        draw_vline(x, arm_top + 1, box->top - arm_top - 1, symbol);
        draw_vline(x, box->bottom + 1, arm_bottom - box->bottom - 1, symbol);
    }

    for (int k = 1; k < east + west; k++) {
        int y = box->top + LANE_ROWS * k;
        chtype symbol;

        if (k == east) {
            symbol = ACS_HLINE | A_BOLD;
        } else {
            symbol = '-';
        }

        draw_hline(arm_left + 1, y, box->left - arm_left - 1, symbol);
        draw_hline(box->right + 1, y, arm_right - box->right - 1, symbol);
    }
}

// number of queue cells taken by cars that already left the simulation queue
static int waiting_offset(const struct Animation *animation, enum ApproachId id, int lane)
{
    int offset = 0;

    for (int i = 0; i < animation->count; i++) {
        const struct MovingVehicle *moving = &animation->moving[i];

        if (moving->from == id && moving->lane == lane && moving->progress <= 0) {
            int behind = -moving->progress;

            if (behind + QUEUE_GAP > offset) {
                offset = behind + QUEUE_GAP;  // leave one cell between the last waiter and the queue
            }
        }
    }
    return offset;
}

// the arrow shows where the car is going to drive, emergency cars are inverse/yellow
static void draw_cars(const struct IntersectionBox *box, enum ApproachId id, int lane, enum LightState light, const struct Lane *queue, int reserved)
{
    int limit;
    int count = count_vehicles(queue);
    chtype color;

    if (light == GREEN) {
        color = COLOR_PAIR(PAIR_GREEN);
    } else {
        color = COLOR_PAIR(PAIR_RED);
    }

    if (id == NORTH || id == SOUTH) {
        limit = ARM_ROWS - ARM_EDGE_GAP;
    } else {
        limit = (ARM_COLS - 2 * ARM_EDGE_GAP) / CAR_STEP_COLS + ARM_EDGE_GAP;
    }

    if (count > limit - reserved) {
        count = limit - reserved;
    }
    if (count < 0) {
        count = 0;
    }

    struct Point slot = stop_point(box, id, lane);
    struct Point step = queue_step(id);
    const struct VehicleNode *node = queue->head;

    // the cars that already left the simulation queue occupy the slots right in front
    slot.x += reserved * step.x;
    slot.y += reserved * step.y;

    for (int i = 0; i < count; i++, node = node->next) {
        struct Point position = { slot.x + i * step.x, slot.y + i * step.y };
        chtype symbol = (chtype)vehicle_arrow(id, node->vehicle.maneuver);

        if (!road_contains(box, position)) {
            continue;
        }

        put(position.x, position.y, symbol | (node->vehicle.privileged ? EMERGENCY_ATTR : color));
    }
}

void render_init()
{
    initscr();
    cbreak();
    noecho();
    curs_set(0);

    if (has_colors()) {
        start_color();
        use_default_colors();
        init_pair(PAIR_GREEN, COLOR_GREEN, -1);
        init_pair(PAIR_RED, COLOR_RED, -1);
        init_pair(PAIR_EMERGENCY, COLOR_YELLOW, -1);
    }

}

void render_shutdown()
{
    endwin();
}

void render_draw(const struct Intersection *intersection, const struct Animation *animation, bool running, const char *status)
{
    struct IntersectionBox box = compute_intersection_box(intersection);
    int last_row = box.bottom + ARM_ROWS;

    erase();

    mvprintw(TITLE_ROW, 0, "skrzyzowanie rutera");
    mvprintw(STEP_ROW, 0, "step %d   served %d   [%s]", intersection->step, intersection->total_served, running ? "AUTO" : "PAUSED");

    draw_road(&box);
    draw_lane_lines(&box, intersection);

    for (int i = 0; i < APPROACH_COUNT; i++) {
        const struct Approach *approach = &intersection->approaches[i];

        for (int l = 0; l < approach->lane_count; l++) {
            int reserved = waiting_offset(animation, (enum ApproachId)i, l);

            draw_cars(&box, (enum ApproachId)i, l, approach->light, &approach->lanes[l], reserved);
        }
    }

    animation_draw(&box, animation, intersection);

    int y = last_row + INFO_GAP;

    for (int i = 0; i < APPROACH_COUNT; i++) {
        const struct Approach *approach = &intersection->approaches[i];
        const char *light;
        short pair;

        if (approach->light == GREEN) {
            light = "green";
            pair = PAIR_GREEN;
        } else {
            light = "red";
            pair = PAIR_RED;
        }

        mvprintw(y + i, LEGEND_INDENT, "%-6s ", approach_names[i]);
        attron(COLOR_PAIR(pair));
        printw("%-5s", light);
        attroff(COLOR_PAIR(pair));
        printw(" lanes %d   cars %d", approach->lane_count, approach_queue_length(approach));
    }

    mvprintw(y + LEGEND_ROWS + LEGEND_GAP, 0, "commands: [n] step   [a] auto   [p] pause   [s] save   [q] quit");
    mvprintw(y + LEGEND_ROWS + INFO_GAP, 0, "arrows = exit direction, inverse/yellow = emergency   %s", status);

    refresh();
}

void render_read_command(char *command, int timeout_ms)
{
    timeout(timeout_ms);  // getch waits at most timeout_ms
    int key = getch();

    if (key == ERR) {
        *command = NULLCHAR;
    } else {
        *command = (char)key;
    }
}



void render_summary(const struct Intersection *intersection)
{
    const struct Stats *stats = &intersection->stats;
    int waiting = 0;

    printf("\n=== summary ===\n");
    printf("steps simulated: %d\n", intersection->step);
    printf("vehicles served: %d\n", intersection->total_served);

    if (intersection->total_served > 0) {
        printf("average wait:    %.2f steps\n", (double)stats->total_wait / intersection->total_served);
    } else {
        printf("average wait:    NaN (no vehicle served)\n");
    }

    printf("\n%-6s %7s %5s %9s\n", "", "served", "left", "max queue");

    for (int i = 0; i < APPROACH_COUNT; i++) {
        int length = approach_queue_length(&intersection->approaches[i]);

        printf("%-6s %7d %5d %9d\n", approach_names[i], stats->served[i], length, stats->max_queue[i]);
        waiting += length;
    }
    printf("\nstill waiting: %d\n", waiting);
}

void render_menu(const char *scenario_path, const char *save_path, const char *error_message)
{
    erase();

    mvprintw(TITLE_ROW, 0, "skrzyzowanie rutera");
    mvprintw(MENU_FIRST_ROW, MENU_INDENT, "[n] new simulation from %s", scenario_path);
    mvprintw(MENU_FIRST_ROW + MOVE_STEP, MENU_INDENT, "[l] load %s (layout from %s)", save_path, scenario_path);
    mvprintw(MENU_FIRST_ROW + INFO_GAP, MENU_INDENT, "[q] quit");

    if (error_message[0] != '\0') {
        attron(COLOR_PAIR(PAIR_RED));
        mvprintw(MENU_ERROR_ROW, 0, "%s", error_message);
        attroff(COLOR_PAIR(PAIR_RED));
    }

    refresh();
}