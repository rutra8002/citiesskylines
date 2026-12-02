#include <stdio.h>
#include <curses.h>
#include <stdlib.h>
#include "render.h"
#include "lane.h"

#define PAIR_GREEN 1
#define PAIR_RED   2

#define CELL_ASPECT 2

#define LANE_COLS (LANE_ROWS * CELL_ASPECT)
#define LANE_ROWS 2


#define ARM_ROWS 10
#define ARM_COLS (ARM_ROWS * CELL_ASPECT)

#define CAR_STEP_COLS CELL_ASPECT

#define HEADER_ROWS 3   // title, step line, blank line
#define LEGEND_ROWS 4   // one line per approach

#define MAX_PATH_POINTS 3  // start, optional turn corner, end

struct IntersectionBox {
    int left, right, top, bottom;
};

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

struct Point {
    int x, y;
};

struct Path {
    struct Point points[MAX_PATH_POINTS];
    int count;
};

static struct Point stop_point(const struct IntersectionBox *box, enum ApproachId id, int lane)
{
    switch (id) {
    case NORTH: return (struct Point){ box->left + LANE_COLS * lane + LANE_COLS / 2, box->top - 1 };
    case SOUTH: return (struct Point){ box->right - LANE_COLS * lane - LANE_COLS / 2, box->bottom + 1 };
    case WEST:  return (struct Point){ box->left - CAR_STEP_COLS + 1, box->bottom - 1 - LANE_ROWS * lane };
    case EAST:  return (struct Point){ box->right + CAR_STEP_COLS - 1, box->top + 1 + LANE_ROWS * lane };
    }
    return (struct Point){0, 0};
}

static struct Point queue_step(enum ApproachId id)
{
    switch (id) {
    case NORTH: return (struct Point){ 0, -1 };
    case SOUTH: return (struct Point){ 0, 1 };
    case WEST:  return (struct Point){ -CAR_STEP_COLS, 0 };
    case EAST:  return (struct Point){ CAR_STEP_COLS, 0 };
    }
    return (struct Point){0, 0};
}

static struct Point exit_point(const struct IntersectionBox *box, enum ApproachId to, int lane)
{
    switch (to) {
    case SOUTH: return (struct Point){ box->left + LANE_COLS * lane + LANE_COLS / 2, box->bottom + ARM_ROWS - 1 };
    case NORTH: return (struct Point){ box->right - LANE_COLS * lane - LANE_COLS / 2, box->top - ARM_ROWS + 1 };
    case EAST:  return (struct Point){ box->right + ARM_COLS - 1, box->bottom - 1 - LANE_ROWS * lane };
    case WEST:  return (struct Point){ box->left - ARM_COLS + 1, box->top + 1 + LANE_ROWS * lane };
    }
    return (struct Point){0, 0};
}

static struct Path build_path(const struct IntersectionBox *box, enum ApproachId from, int lane, enum Maneuver maneuver)
{
    enum ApproachId to = approach_destination(from, maneuver);
    struct Path path = {0};

    path.points[path.count++] = stop_point(box, from, lane);
    path.points[path.count++] = exit_point(box, to, lane);
    return path;
}

static int segment_length(struct Point a, struct Point b)
{
    return abs(b.y - a.y) * CELL_ASPECT + abs(b.x - a.x);
}

static struct Point path_position(const struct Path *path, int steps)
{
    int distance = steps * CELL_ASPECT;

    for (int i = 1; i < path->count; i++) {
        struct Point a = path->points[i - 1];
        struct Point b = path->points[i];
        int segment = segment_length(a, b);

        if (segment > 0 && distance <= segment) {
            return (struct Point){ a.x + (b.x - a.x) * distance / segment,a.y + (b.y - a.y) * distance / segment };
        }
        distance -= segment;
    }
    return path->points[path->count - 1];
}
static void draw_cars(const struct IntersectionBox *box, enum ApproachId id, int lane, enum LightState light, int count)
{
    int limit;
    chtype car;

    if (light == GREEN) {
        car = ACS_DIAMOND | COLOR_PAIR(PAIR_GREEN);
    } else {
        car = ACS_DIAMOND | COLOR_PAIR(PAIR_RED);
    }

    if (id == NORTH || id == SOUTH) {
        limit = ARM_ROWS - 1;
    } else {
        limit = (ARM_COLS - 2) / CAR_STEP_COLS + 1;
    }

    if (count > limit) {
        count = limit;
    }

    struct Point slot = stop_point(box, id, lane);
    struct Point step = queue_step(id);

    for (int i = 0; i < count; i++) {
        put(slot.x + i * step.x, slot.y + i * step.y, car);
    }
}

static void draw_moving_cars(const struct IntersectionBox *box, const struct Intersection *intersection)
{
    for (int i = 0; i < intersection->moving_count; i++) {
        const struct MovingVehicle *moving = &intersection->moving[i];
        struct Path path = build_path(box, moving->from, moving->lane, moving->maneuver);
        struct Point position = path_position(&path, moving->progress);

        put(position.x, position.y, ACS_DIAMOND | COLOR_PAIR(PAIR_GREEN));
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
    }

}

void render_shutdown()
{
    endwin();
}

void render_draw(const struct Intersection *intersection, bool running, const char *status)
{
    struct IntersectionBox box = compute_intersection_box(intersection);
    int last_row = box.bottom + ARM_ROWS;

    erase();

    mvprintw(0, 0, "skrzyzowanie rutera");
    mvprintw(1, 0, "step %d   served %d   [%s]", intersection->step, intersection->total_served, running ? "AUTO" : "PAUSED");

    draw_road(&box);
    draw_lane_lines(&box, intersection);

    for (int i = 0; i < 4; i++) {
        const struct Approach *approach = &intersection->approaches[i];

        for (int l = 0; l < approach->lane_count; l++) {
            draw_cars(&box, (enum ApproachId)i, l, approach->light, count_vehicles(&approach->lanes[l]));
            draw_moving_cars(&box, intersection);
        }
    }

    int y = last_row + 2;

    for (int i = 0; i < 4; i++) {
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

        mvprintw(y + i, 4, "%-6s ", approach_names[i]);
        attron(COLOR_PAIR(pair));
        printw("%-5s", light);
        attroff(COLOR_PAIR(pair));
        printw(" lanes %d   cars %d", approach->lane_count, approach_queue_length(approach));
    }

    mvprintw(y + LEGEND_ROWS + 1, 0, "commands: [n] step   [a] auto   [p] pause   [s] save   [q] quit");
    mvprintw(y + LEGEND_ROWS + 2, 0, "%s", status);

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

    for (int i = 0; i < 4; i++) {
        int length = approach_queue_length(&intersection->approaches[i]);

        printf("%-6s %7d %5d %9d\n", approach_names[i], stats->served[i], length, stats->max_queue[i]);
        waiting += length;
    }
    printf("\nstill waiting: %d\n", waiting);
}

void render_menu(const char *scenario_path, const char *save_path, const char *error_message)
{
    erase();

    mvprintw(0, 0, "skrzyzowanie rutera");
    mvprintw(2, 2, "[n] new simulation from %s", scenario_path);
    mvprintw(3, 2, "[l] load %s (layout from %s)", save_path, scenario_path);
    mvprintw(4, 2, "[q] quit");

    if (error_message[0] != '\0') {
        attron(COLOR_PAIR(PAIR_RED));
        mvprintw(6, 0, "%s", error_message);
        attroff(COLOR_PAIR(PAIR_RED));
    }

    refresh();
}
