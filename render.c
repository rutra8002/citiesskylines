#include <stdio.h>

#include "render.h"
#include "lane.h"

#define COLOR_RESET "\x1b[0m"
#define CAR_GREEN   "\x1b[32m◆" COLOR_RESET
#define CAR_RED     "\x1b[31m◆" COLOR_RESET

#define COLUMNS (2 * (ARM_H + LANE_COLS * MAX_LANES) + 1)
#define ROWS (2 * (ARM_V + LANE_ROWS * MAX_LANES) + 1)

#define CX (COLUMNS/2)
#define CY (ROWS/2)

#define LANE_COLS 4
#define LANE_ROWS 2


#define ARM_H 20
#define ARM_V (ARM_H/2)

#define CAR_SPACING 2

struct IntersectionBox {
    int left, right, top, bottom;
};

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

static struct IntersectionBox compute_intersection_box(const struct Intersection *intersection)
{
    struct IntersectionBox box;

    box.left = CX - LANE_COLS * intersection->approaches[NORTH].lane_count;
    box.right = CX + LANE_COLS * intersection->approaches[SOUTH].lane_count;
    box.top = CY - LANE_ROWS * intersection->approaches[EAST].lane_count;
    box.bottom = CY + LANE_ROWS * intersection->approaches[WEST].lane_count;

    return box;
}

static void draw_road(const struct IntersectionBox *box)
{
    int arm_top = box->top - ARM_V;
    int arm_bottom = box->bottom + ARM_V;
    int arm_left = box->left - ARM_H;
    int arm_right = box->right + ARM_H;

    // walls of the vertical road, interrupted by the horizontal road
    vline(box->left, arm_top, box->top - arm_top + 1, "│");
    vline(box->right, arm_top, box->top - arm_top + 1, "│");
    vline(box->left, box->bottom, arm_bottom - box->bottom + 1, "│");
    vline(box->right, box->bottom, arm_bottom - box->bottom + 1, "│");

    // walls of the horizontal road, interrupted by the vertical road
    hline(arm_left, box->top, ARM_H, "─");
    hline(box->right + 1, box->top, ARM_H, "─");
    hline(arm_left, box->bottom, ARM_H, "─");
    hline(box->right + 1, box->bottom, ARM_H, "─");

    // close off the far ends of the four arms
    vline(arm_left, box->top, box->bottom - box->top + 1, "│");
    vline(arm_right, box->top, box->bottom - box->top + 1, "│");
    hline(box->left + 1, arm_top, box->right - box->left - 1, "─");
    hline(box->left + 1, arm_bottom, box->right - box->left - 1, "─");

    // far corners of the vertical road
    put(box->left, arm_top, "┌");
    put(box->right, arm_top, "┐");
    put(box->left, arm_bottom, "└");
    put(box->right, arm_bottom, "┘");

    // far corners of the horizontal road
    put(arm_left, box->top, "┌");
    put(arm_left, box->bottom, "└");
    put(arm_right, box->top, "┐");
    put(arm_right, box->bottom, "┘");

    // where the arms meet the intersection
    put(box->left, box->top, "┘");
    put(box->right, box->top, "└");
    put(box->left, box->bottom, "┐");
    put(box->right, box->bottom, "┌");
}


static void draw_lane_lines(const struct IntersectionBox *box, const struct Intersection *intersection)
{
    int arm_top = box->top - ARM_V;
    int arm_bottom = box->bottom + ARM_V;
    int arm_left = box->left - ARM_H;
    int arm_right = box->right + ARM_H;

    int north = intersection->approaches[NORTH].lane_count;
    int south = intersection->approaches[SOUTH].lane_count;
    int east = intersection->approaches[EAST].lane_count;
    int west = intersection->approaches[WEST].lane_count;

    for (int k = 1; k < north + south; k++) {
        int x = box->left + LANE_COLS * k;
        const char *symbol;

        if (k == north) {
            symbol = "║";
        } else {
            symbol = "|";
        }

        vline(x, arm_top + 1, box->top - arm_top - 1, symbol);
        vline(x, box->bottom + 1, arm_bottom - box->bottom - 1, symbol);
    }

    for (int k = 1; k < east + west; k++) {
        int y = box->top + LANE_ROWS * k;
        const char *symbol;

        if (k == east) {
            symbol = "═";
        } else {
            symbol = "-";
        }

        hline(arm_left + 1, y, box->left - arm_left - 1, symbol);
        hline(box->right + 1, y, arm_right - box->right - 1, symbol);
    }
}

static void draw_cars(const struct IntersectionBox *box, enum ApproachId id, int lane, enum LightState light, int count)
{
    int limit;
    const char *car;

    if (light == GREEN) {
        car = CAR_GREEN;
    } else {
        car = CAR_RED;
    }

    if (id == NORTH || id == SOUTH) {
        limit = ARM_V - 1;
    } else {
        limit = (ARM_H - 2) / CAR_SPACING + 1;
    }

    if (count > limit) {
        count = limit;
    }

    for (int i = 0; i < count; i++) {
        switch (id) {
        case NORTH:
            put(box->left + LANE_COLS * lane + LANE_COLS / 2, box->top - 1 - i, car);
            break;
        case SOUTH:
            put(box->right - LANE_COLS * lane - LANE_COLS / 2, box->bottom + 1 + i, car);
            break;
        case WEST:
            put(box->left - CAR_SPACING - i * CAR_SPACING + 1, box->bottom - 1 - LANE_ROWS * lane, car);
            break;
        case EAST:
            put(box->right + CAR_SPACING + i * CAR_SPACING - 1, box->top + 1 + LANE_ROWS * lane, car);
            break;
        }
    }
}

static void print_frame(int first_row, int last_row)
{
    for (int y = first_row; y <= last_row; y++) {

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
    struct IntersectionBox box = compute_intersection_box(intersection);

    clear_frame();
    draw_road(&box);
    draw_lane_lines(&box, intersection);

    for (int i = 0; i < 4; i++) {
        const struct Approach *approach = &intersection->approaches[i];

        for (int l = 0; l < approach->lane_count; l++) {
            draw_cars(&box, (enum ApproachId)i, l, approach->light, count_vehicles(&approach->lanes[l]));
        }
    }

    printf("skrzyżowanie rutera\n");
    printf("step %d   served %d\n\n",
           intersection->step, intersection->total_served);

    print_frame(box.top - ARM_V, box.bottom + ARM_V);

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
        printf("    %-6s %-5s lanes %d   cars %d\n",
               approach_names[i],
               light, approach->lane_count, sum);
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

void render_lane_count_error(int approach, int value)
{
    fprintf(stderr, "error: invalid lane count %d for approach '%s' (allowed: %d-%d)\n",
            value, approach_names[approach], MIN_LANES, MAX_LANES);
}