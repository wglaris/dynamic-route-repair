/*
 * Dynamic Route Repair
 *
 * Initial framework: Artem Polyvyanyy, University of Melbourne, August 2026.
 * Linked-list helper attributions are retained beside their definitions.
 * See ACKNOWLEDGEMENTS.md for the framework and helper sources.
 */

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <stdint.h>

// various separators used in input/output
#define SEP0 '$'
#define SEP1 "==STAGE %d=======================================\n"
#define SEP2 "------------------------------------------------\n"
#define SEP3 "================================================\n"

// ASCII codes used in grid visualizations
#define CELL_CODE_INITIAL       73 // 'I' - initial cell
#define CELL_CODE_GOAL          71 // 'G' - goal cell
#define CELL_CODE_BLOCK         35 // '#' - block cell
#define CELL_CODE_EMPTY         32 // ' ' - empty cell
#define CELL_CODE_VISITED       42 // '*' - visited cell

// route statuses
#define ROUTE_STATUS_UNKNOWN    0 // Unknown route status
#define ROUTE_INVALID_INITIAL   1 // Initial cell in the route is wrong!
#define ROUTE_INVALID_GOAL      2 // Goal cell in the route is wrong!
#define ROUTE_INVALID_MOVE      3 // There is an illegal move in this route!
#define ROUTE_INVALID_BLOCK     4 // There is a block on this route!
#define ROUTE_VALID             5 // The route is valid!

#define DIRECTIONS 4
#define LABEL_BASE 10

#define MAX_CELLS_PER_LINE      5 // max number of cells to print per line

/* type definitions ----------------------------------------------------------*/

// grid cell
typedef struct {
    int row;              // row of the cell
    int col;              // column of the cell
    unsigned int counter;   // counter value associated with this cell
} cell_t;

// state in a route
typedef struct state state_t;
struct state {
    cell_t *cell;           // pointer to a cell
    state_t *next;          // pointer to the next state in the route
};

// route (implemented as a linked list)
typedef struct {
    state_t *head;  // pointer to the node in the head of the linked list
    state_t *tail;  // pointer to the node in the tail of the linked list
} route_t;

// grid dimension, endpoint and block
typedef struct {
    int rows;
    int cols;
    cell_t initial;
    cell_t goal;
    unsigned char *blocked;
    size_t block_count;
} grid_t;


/* function prototypes -------------------------------------------------------*/
route_t* make_empty_route(void);
void free_state(state_t*);
void free_route(route_t* R);
route_t* insert_at_head(route_t*, cell_t*);
route_t* insert_at_tail(route_t*, cell_t*);

int read_cell(cell_t *cell);
grid_t *read_grid(void);
route_t *read_route(void);
int same_cell(cell_t first, cell_t second);
int in_grid(const grid_t *grid, cell_t cell);
size_t cell_index(const grid_t *grid, cell_t cell);
int legal_move(cell_t first, cell_t second);
int check_route(const grid_t *grid, const route_t *route);
void print_route(const route_t *route);
void print_status(int status);
void print_stage_zero(const grid_t *grid, const route_t *route);

void print_grid(const grid_t *grid, const route_t *route);
void print_stage_one(const grid_t *grid, route_t *route);
cell_t adjacent_cell(cell_t cell, int direction);
state_t *first_break(const grid_t *grid, const route_t *route);
state_t *search_repair(const grid_t *grid, state_t *start,
    size_t *distance);
route_t *trace_repair(const grid_t *grid, cell_t end,
    const size_t *distance);
void splice_repair(state_t *start, state_t *end, route_t *fragment);
int repair_route(const grid_t *grid, route_t *route);
int read_configuration(grid_t *grid);
void print_configuration(const grid_t *grid, route_t *route);
void process_stage_two(grid_t *grid, route_t *route);


/* where it all happens ------------------------------------------------------*/
int
main(void) {
    grid_t *grid = read_grid();
    route_t *route = read_route();

    print_stage_zero(grid, route);
    print_stage_one(grid, route);
    process_stage_two(grid, route);
    free_route(route);
    free(grid->blocked);
    free(grid);
    return EXIT_SUCCESS;        // we are done! algorithms are fun!!!
}

// Read one coordinate, allowing whitespace before its opening bracket
int
read_cell(cell_t *cell) {
    return scanf(" [%d,%d]", &cell->row, &cell->col) == 2;
}

// Allocate the grid and read the initial obstacle configuration
grid_t *
read_grid(void) {
    grid_t *grid = malloc(sizeof(*grid));
    assert(grid != NULL);
    int count = scanf("%dx%d", &grid->rows, &grid->cols);
    assert(count == 2 && grid->rows > 0 && grid->cols > 0);
    assert((size_t)grid->rows <= SIZE_MAX / (size_t)grid->cols);
    size_t cells = (size_t)grid->rows * (size_t)grid->cols;
    grid->blocked = malloc(cells * sizeof(*grid->blocked));
    assert(grid->blocked != NULL);
    for (size_t i = 0; i < cells; i++) {
        grid->blocked[i] = 0;
    }
    grid->block_count = 0;
    count = read_cell(&grid->initial);
    assert(count);
    count = read_cell(&grid->goal);
    assert(count);
    cell_t cell = {0};
    while (read_cell(&cell)) {
        assert(in_grid(grid, cell));
        size_t index = cell_index(grid, cell);
        if (!grid->blocked[index]) {
            grid->blocked[index] = 1;
            grid->block_count++;
        }
    }
    char delimiter;
    count = scanf(" %c", &delimiter);
    assert(count == 1 && delimiter == SEP0);
    return grid;
}

// Stop at EOF or the delimiter introducing a later block configuration
route_t *
read_route(void) {
    route_t *route = make_empty_route();
    cell_t cell = {0};
    while (read_cell(&cell)) {
        cell_t *addr = malloc(sizeof(*addr));
        assert(addr != NULL);
        *addr = cell;
        insert_at_tail(route, addr);
        char next;
        int count = scanf(" %c", &next);
        if (count != 1 || next == SEP0) {
            if (count == 1) {
                ungetc(next, stdin);
            }
            break;
        }
        assert(next == '-');
        count = scanf("%c", &next);
        assert(count == 1 && next == '>');
    }
    return route;
}

int
same_cell(cell_t first, cell_t second) {
    return first.row == second.row && first.col == second.col;
}

int
in_grid(const grid_t *grid, cell_t cell) {
    return cell.row >= 0 && cell.row < grid->rows
        && cell.col >= 0 && cell.col < grid->cols;
}

size_t
cell_index(const grid_t *grid, cell_t cell) {
    return (size_t)cell.row * (size_t)grid->cols + (size_t)cell.col;
}

int
legal_move(cell_t first, cell_t second) {
    //Widen before subtraction to avoid overflow on extreme coordinates
    long long dr = (long long)second.row - first.row;
    long long dc = (long long)second.col - first.col;
    return (dr == 0 && (dc == 1 || dc == -1))
        || (dc == 0 && (dr == 1 || dr == -1));
}

// Complete each check before proceeding to the next status category
int
check_route(const grid_t *grid, const route_t *route) {
    if (route->head == NULL
            || !same_cell(*route->head->cell, grid->initial)) {
        return ROUTE_INVALID_INITIAL;
    }
    if (!same_cell(*route->tail->cell, grid->goal)) {
        return ROUTE_INVALID_GOAL;
    }
    for (const state_t *node = route->head; node; node = node->next) {
        if (!in_grid(grid, *node->cell)
                || (node->next
                    && !legal_move(*node->cell, *node->next->cell))) {
            return ROUTE_INVALID_MOVE;
        }
    }
    for (const state_t *node = route->head; node; node = node->next) {
        if (grid->blocked[cell_index(grid, *node->cell)]) {
            return ROUTE_INVALID_BLOCK;
        }
    }
    return ROUTE_VALID;
}

// Print the route with at most five cells per line
void
print_route(const route_t *route) {
    int on_line = 0;
    for (const state_t *node = route->head; node; node = node->next) {
        printf("[%d,%d]", node->cell->row, node->cell->col);
        on_line++;
        if (node->next == NULL) {
            printf(".\n");
        } else {
            printf("->");
            if (on_line == MAX_CELLS_PER_LINE) {
                printf("\n");
                on_line = 0;
            }
        }
    }
}

// Print the message corresponding to the route status
void
print_status(int status) {
    switch (status) {
        case ROUTE_INVALID_INITIAL:
            puts("Initial cell in the route is wrong!");
            break;
        case ROUTE_INVALID_GOAL:
            puts("Goal cell in the route is wrong!");
            break;
        case ROUTE_INVALID_MOVE:
            puts("There is an illegal move in this route!");
            break;
        case ROUTE_INVALID_BLOCK:
            puts("There is a block on this route!");
            break;
        case ROUTE_VALID:
            puts("The route is valid!");
            break;
    }
}

// Print the grid summary, proposed route and its status
void
print_stage_zero(const grid_t *grid, const route_t *route) {
    printf(SEP1, 0);
    printf("The grid has %d rows and %d columns.\n", grid->rows, grid->cols);
    printf("The grid has %zu block(s).\n", grid->block_count);
    printf("The initial cell in the grid is [%d,%d].\n",
        grid->initial.row, grid->initial.col);
    printf("The goal cell in the grid is [%d,%d].\n",
        grid->goal.row, grid->goal.col);
    puts("The proposed route in the grid is:");
    print_route(route);
    print_status(check_route(grid, route));
}

// Free a route node and its cell
void
free_state(state_t* state) {
    if (state) {
        free(state->cell);
        free(state);
    }
}

// Adapted version of the make_empty_list function by Alistair Moffat:
// https://people.eng.unimelb.edu.au/ammoffat/ppsaa/c/listops.c
// Data type and variable names changed
route_t
*make_empty_route(void) {
    route_t *R;
    R = (route_t*)malloc(sizeof(*R));
    assert(R!=NULL);
    R->head = R->tail = NULL;
    return R;
}

// Adapted version of the free_list function by Alistair Moffat:
// https://people.eng.unimelb.edu.au/ammoffat/ppsaa/c/listops.c
// Data type and variable names changed
void
free_route(route_t* R) {
    state_t *curr, *prev;
    assert(R!=NULL);
    curr = R->head;
    while (curr) {
        prev = curr;
        curr = curr->next;
        free_state(prev);
    }
    free(R);
}

// Adapted version of the insert_at_head function by Alistair Moffat:
// https://people.eng.unimelb.edu.au/ammoffat/ppsaa/c/listops.c
// Data type and variable names changed
route_t
*insert_at_head(route_t* R, cell_t* addr) {
    assert(R!=NULL);
    state_t *new;
    new = (state_t*)malloc(sizeof(*new));
    assert(new!=NULL);
    new->cell = addr;
    new->next = R->head;
    R->head = new;
    if (R->tail==NULL) { /* this is the first insertion into the route */
        R->tail = new;
    }
    return R;
}

// Adapted version of the insert_at_foot function by Alistair Moffat:
// https://people.eng.unimelb.edu.au/ammoffat/ppsaa/c/listops.c
// Data type and variable names changed
route_t
*insert_at_tail(route_t* R, cell_t* addr) {
    assert(R!=NULL);
    state_t *new;
    new = (state_t*)malloc(sizeof(*new));
    assert(new!=NULL);
    new->cell = addr;
    new->next = NULL;
    if (R->tail==NULL) { /* this is the first insertion into the route */
        R->head = R->tail = new;
    } else {
        R->tail->next = new;
        R->tail = new;
    }
    return R;
}

// Draw route visits without changing the obstacle configuration
void
print_grid(const grid_t *grid, const route_t *route) {
    size_t cells = (size_t)grid->rows * grid->cols;
    unsigned char *display = malloc(cells * sizeof(*display));
    assert(display != NULL);
    for (size_t i = 0; i < cells; i++) {
        display[i] = CELL_CODE_EMPTY;
    }
    for (const state_t *node = route->head; node; node = node->next) {
        if (in_grid(grid, *node->cell)) {
            display[cell_index(grid, *node->cell)] = CELL_CODE_VISITED;
        }
    }
    for (size_t i = 0; i < cells; i++) {
        if (grid->blocked[i]) {
            display[i] = CELL_CODE_BLOCK;
        }
    }
    display[cell_index(grid, grid->initial)] = CELL_CODE_INITIAL;
    display[cell_index(grid, grid->goal)] = CELL_CODE_GOAL;
    putchar(' ');
    for (int col = 0; col < grid->cols; col++) {
        putchar('0' + col % LABEL_BASE);
    }
    putchar('\n');
    for (int row = 0; row < grid->rows; row++) {
        putchar('0' + row % LABEL_BASE);
        for (int col = 0; col < grid->cols; col++) {
            putchar(display[(size_t)row * grid->cols + col]);
        }
        putchar('\n');
    }
    free(display);
}

// Perform one repair attempt only when obstacles invalidate the route
void
print_stage_one(const grid_t *grid, route_t *route) {
    printf(SEP1, 1);
    print_grid(grid, route);
    if (check_route(grid, route) != ROUTE_INVALID_BLOCK) {
        return;
    }
    int repaired = repair_route(grid, route);
    printf(SEP2);
    print_grid(grid, route);
    printf(SEP2);
    if (repaired) {
        print_route(route);
        print_status(check_route(grid, route));
    } else {
        puts("The route cannot be repaired!");
    }
}

// Enumerate neighbours in the required up, down, left, right order
cell_t
adjacent_cell(cell_t cell, int direction) {
    const int dr[DIRECTIONS] = {-1, 1, 0, 0};
    const int dc[DIRECTIONS] = {0, 0, -1, 1};
    cell.row += dr[direction];
    cell.col += dc[direction];
    return cell;
}

// Return the node immediately before the first blocked route cell
state_t *
first_break(const grid_t *grid, const route_t *route) {
    state_t *previous = NULL;
    for (state_t *node = route->head; node; node = node->next) {
        if (grid->blocked[cell_index(grid, *node->cell)]) {
            return previous;
        }
        previous = node;
    }
    return NULL;
}

// Stop BFS as soon as a reachable cell in the route suffix is enqueued
state_t *
search_repair(const grid_t *grid, state_t *start, size_t *distance) {
    size_t cells = (size_t)grid->rows * grid->cols;
    assert(cells <= SIZE_MAX / sizeof(cell_t));
    assert(cells <= SIZE_MAX / sizeof(state_t *));
    cell_t *queue = malloc(cells * sizeof(*queue));
    state_t **targets = malloc(cells * sizeof(*targets));
    assert(queue != NULL && targets != NULL);
    for (size_t i = 0; i < cells; i++) {
        distance[i] = SIZE_MAX;
        targets[i] = NULL;
    }
    // Keep the first occurrence when a suffix coordinate is repeated
    for (state_t *node = start->next; node; node = node->next) {
        size_t i = cell_index(grid, *node->cell);
        if (!grid->blocked[i] && targets[i] == NULL) {
            targets[i] = node;
        }
    }
    size_t head = 0, tail = 0;
    queue[tail++] = *start->cell;
    distance[cell_index(grid, *start->cell)] = 0;
    state_t *end = NULL;
    while (head < tail && end == NULL) {
        cell_t current = queue[head++];
        size_t value = distance[cell_index(grid, current)];
        for (int d = 0; d < DIRECTIONS; d++) {
            cell_t next = adjacent_cell(current, d);
            if (!in_grid(grid, next)) {
                continue;
            }
            size_t i = cell_index(grid, next);
            if (grid->blocked[i] || distance[i] != SIZE_MAX) {
                continue;
            }
            distance[i] = value + 1;
            queue[tail++] = next;
            if (targets[i] != NULL) {
                end = targets[i];
                break;
            }
        }
    }
    free(targets);
    free(queue);
    return end;
}

// Trace decreasing distances with the specified neighbour tie order
route_t *
trace_repair(const grid_t *grid, cell_t end, const size_t *distance) {
    route_t *fragment = make_empty_route();
    cell_t current = end;
    while (distance[cell_index(grid, current)] != 0) {
        cell_t *cell = malloc(sizeof(*cell));
        assert(cell != NULL);
        *cell = current;
        insert_at_head(fragment, cell);
        size_t best = distance[cell_index(grid, current)];
        cell_t chosen = current;
        for (int d = 0; d < DIRECTIONS; d++) {
            cell_t next = adjacent_cell(current, d);
            if (in_grid(grid, next)) {
                size_t value = distance[cell_index(grid, next)];
                if (value < best) {
                    best = value;
                    chosen = next;
                }
            }
        }
        assert(best < distance[cell_index(grid, current)]);
        current = chosen;
    }
    return fragment;
}

// Replace the broken nodes and retain the existing reconnection node
void
splice_repair(state_t *start, state_t *end, route_t *fragment) {
    state_t *node = start->next;
    while (node != end) {
        state_t *next = node->next;
        free_state(node);
        node = next;
    }
    // The final fragment node duplicates the existing end node
    state_t *previous = start;
    node = fragment->head;
    while (node != fragment->tail) {
        previous->next = node;
        previous = node;
        node = node->next;
    }
    previous->next = end;
    free_state(fragment->tail);
    free(fragment);
}

// Leave the route unchanged if no reconnection can be found
int
repair_route(const grid_t *grid, route_t *route) {
    state_t *start = first_break(grid, route);
    if (start == NULL) {
        return 0;
    }
    size_t cells = (size_t)grid->rows * grid->cols;
    assert(cells <= SIZE_MAX / sizeof(size_t));
    size_t *distance = malloc(cells * sizeof(*distance));
    assert(distance != NULL);
    state_t *end = search_repair(grid, start, distance);
    if (end != NULL) {
        route_t *fragment = trace_repair(grid, *end->cell, distance);
        splice_repair(start, end, fragment);
    }
    free(distance);
    return end != NULL;
}

// Replace all obstacles after a separator, including empty configurations
int
read_configuration(grid_t *grid) {
    char separator;
    int count = scanf(" %c", &separator);
    if (count != 1) {
        return 0;
    }
    assert(separator == SEP0);
    size_t cells = (size_t)grid->rows * grid->cols;
    for (size_t i = 0; i < cells; i++) {
        grid->blocked[i] = 0;
    }
    grid->block_count = 0;
    cell_t cell = {0};
    while (read_cell(&cell)) {
        assert(in_grid(grid, cell));
        size_t i = cell_index(grid, cell);
        if (!grid->blocked[i]) {
            grid->blocked[i] = 1;
            grid->block_count++;
        }
    }
    return 1;
}

// Retain successful repairs even if a later broken segment cannot be fixed
void
print_configuration(const grid_t *grid, route_t *route) {
    print_grid(grid, route);
    int status = check_route(grid, route);
    if (status == ROUTE_INVALID_BLOCK) {
        int repaired = 1;
        while (status == ROUTE_INVALID_BLOCK && repaired) {
            repaired = repair_route(grid, route);
            status = check_route(grid, route);
        }
        printf(SEP2);
        print_grid(grid, route);
        printf(SEP2);
        if (repaired && status == ROUTE_VALID) {
            print_route(route);
            print_status(status);
        } else {
            puts("The route cannot be repaired!");
        }
    }
    printf(SEP3);
}

// Print the Stage 2 header once and keep the latest route for every update
void
process_stage_two(grid_t *grid, route_t *route) {
    if (!read_configuration(grid)) {
        printf(SEP3);
        return;
    }
    printf(SEP1, 2);
    do {
        print_configuration(grid, route);
    } while (read_configuration(grid));
}
