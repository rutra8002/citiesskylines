#include <stdio.h>

#include "render.h"
#include "lane.h"

#define COLUMNS 80
#define ROWS 18

#define CX (COLUMNS/2)
#define CY (ROWS/2)

#define H_HALF 2
#define V_HALF 5

#define ARM_V 5
#define ARM_H 13

#define CAR_SPACING 2

#define TOP    (CY - ARM_V - H_HALF)
#define BOTTOM (CY + ARM_V + H_HALF)
#define LEFT   (CX - ARM_H - V_HALF)
#define RIGHT  (CX + ARM_H + V_HALF)

static const char* frame[ROWS][COLUMNS];

static const char *const approach_names[4] = { "north", "south", "east", "west" };

static void put(int x, int y, const char *symbol)
{
    if (x >= 0 && x < COLUMNS && y >= 0 && y < ROWS) {
        frame[y][x] = symbol;
    }
}

static void hline(int x, int y, int length, const char *symbol)
{
    for (int i = 0; i < length; i++) {
        put(x + i, y, symbol);
    }
}

static void vline(int x, int y, int length, const char *symbol)
{
    for (int i = 0; i < length; i++) {
        put(x, y + i, symbol);
    }
}

static void clear_frame(void)
{
    for (int y = 0; y < ROWS; y++) {
        for (int x = 0; x < COLUMNS; x++) {
            frame[y][x] = NULL;
        }
    }
}

static void draw_road(void)
{
    // walls of the vertical road, interrupted by the horizontal road
    int upper = CY - H_HALF - TOP + 1;
    int lower = BOTTOM - (CY + H_HALF) + 1;

    vline(CX - V_HALF, TOP, upper, "│");
    vline(CX + V_HALF, TOP, upper, "│");
    vline(CX - V_HALF, CY + H_HALF, lower, "│");
    vline(CX + V_HALF, CY + H_HALF, lower, "│");

    // walls of the horizontal road, interrupted by the vertical road
    hline(LEFT, CY - H_HALF, ARM_H, "─");
    hline(CX + V_HALF + 1, CY - H_HALF, ARM_H, "─");
    hline(LEFT, CY + H_HALF, ARM_H, "─");
    hline(CX + V_HALF + 1, CY + H_HALF, ARM_H, "─");

    // close off the far ends of the four arms
    vline(LEFT, CY - H_HALF, 2 * H_HALF + 1, "│");
    vline(RIGHT, CY - H_HALF, 2 * H_HALF + 1, "│");
    hline(CX - V_HALF + 1, TOP, 2 * V_HALF - 1, "─");
    hline(CX - V_HALF + 1, BOTTOM, 2 * V_HALF - 1, "─");

    // far corners of the vertical road
    put(CX - V_HALF, TOP, "┌");
    put(CX + V_HALF, TOP, "┐");
    put(CX - V_HALF, BOTTOM, "└");
    put(CX + V_HALF, BOTTOM, "┘");

    // far corners of the horizontal road
    put(LEFT, CY - H_HALF, "┌");
    put(LEFT, CY + H_HALF, "└");
    put(RIGHT, CY - H_HALF, "┐");
    put(RIGHT, CY + H_HALF, "┘");

    // where the arms meet the intersection
    put(CX - V_HALF, CY - H_HALF, "┘");
    put(CX + V_HALF, CY - H_HALF, "└");
    put(CX - V_HALF, CY + H_HALF, "┐");
    put(CX + V_HALF, CY + H_HALF, "┌");
}

static void draw_lane(enum ApproachId id, int lane, int lane_count, int count)
{
    int limit;

    if (id == NORTH || id == SOUTH) {
        limit = ARM_V - 1;
    } else {
        limit = (ARM_H - 2) / CAR_SPACING + 1;
    }

    if (count > limit) {
        count = limit;
    }

    int dx = -(lane_count - 1) + 2 * lane;     // vertical roads: lanes 2 columns apart
    int dy = -(lane_count - 1) + 2*lane;     // horizontal roads: lanes 1 row apart

    for (int i = 0; i < count; i++) {
        switch (id) {
        case NORTH:
            put(CX + dx - CAR_SPACING, CY - H_HALF - 1 - i, "◆");
            break;
        case SOUTH:
            put(CX - dx + CAR_SPACING, CY + H_HALF + 1 + i, "◆");
            break;
        case WEST:
            put(CX - V_HALF - CAR_SPACING - i * CAR_SPACING, CY - dy, "◆");
            break;
        case EAST:
            put(CX + V_HALF + CAR_SPACING + i * CAR_SPACING, CY + dy, "◆");
            break;
        }
    }
}

static void print_frame(void)
{
    for (int y = 0; y < ROWS; y++) {

        for (int x = 0; x <= COLUMNS - 1; x++) {
            const char* symbol = frame[y][x];

            if (symbol == NULL) {
                symbol = " ";
            }

            printf("%s", symbol);
        }

        printf("\n");
    }
}

void render_draw(const struct Intersection* intersection)
{
    clear_frame();
    draw_road();

    for (int i = 0; i < 4; i++) {
        const struct Approach *approach = &intersection->approaches[i];

        for (int l = 0; l < approach->lane_count; l++) {
            draw_lane((enum ApproachId)i, l, approach->lane_count,
                      count_vehicles(&approach->lanes[l]));
        }
    }

    printf("skrzyżowanie rutera\n");
    printf("step %d   served %d   lanes %d\n\n",
           intersection->step, intersection->total_served,
           intersection->approaches[NORTH].lane_count);

    print_frame();

    printf("\n");
    for (int i = 0; i < 4; i++) {
        const struct Approach* approach = &intersection->approaches[i];
        const char* light;

        if (approach->light == GREEN) {
            light = "green";
        } else {
            light = "red";
        }
        int sum=0;
        for (int l = 0; l < approach->lane_count; l++) {
            sum += count_vehicles(&approach->lanes[l]);
        }
        printf("    %-6s %-5s cars %d\n",
               approach_names[i],
               light, sum);
    }
}

int render_read_command(char *command)
{
    printf("\ncommands: [n] next step   [q] quit\n> ");
    return scanf(" %c", command) == 1;
}

void render_unknown_command(void)
{
    printf("unknown command, use 'n' or 'q'\n");
}

static int approach_queue_length(const struct Approach *approach)
{
    int sum = 0;

    for (int l = 0; l < approach->lane_count; l++) {
        sum += count_vehicles(&approach->lanes[l]);
    }
    return sum;
}

void render_summary(const struct Intersection *intersection)
{
    int waiting = 0;

    printf("\n=== summary ===\n");
    printf("steps simulated: %d\n", intersection->step);
    printf("vehicles served: %d\n", intersection->total_served);
    printf("vehicles left:\n");

    for (int i = 0; i < 4; i++) {
        int length = approach_queue_length(&intersection->approaches[i]);

        printf("%-6s %d\n", approach_names[i], length);
        waiting += length;
    }
    printf("still waiting: %d\n", waiting);
}