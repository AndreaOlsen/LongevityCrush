#include <stdlib.h>
#include <math.h>
#include "grid.h"
#include "body.h"
#include "symbol.h"

struct grid
{
    size_t rows;
    size_t cols;
    double cell; // Size of each cell in the grid
    vector_t origin;
    cell_t *cells;

    // Cells currently being swapped
    cell_t *swap_a;
    cell_t *swap_b;
};

// Calculate the index of a cell in the grid
static inline size_t idx(const grid_t *g, size_t r, size_t c)
{
    return r * g->cols + c;
}

// Calculate the center of a cell in the grid
vector_t centre_at(const grid_t *g, size_t r, size_t c)
{
    double h = g->cell * 0.5;
    return (vector_t){
        g->origin.x + c * g->cell + h,
        g->origin.y + r * g->cell + h};
}

// Check if placing a symbol at (r, c) causes a match
static bool causes_match(const grid_t *g, size_t r, size_t c, size_t sym)
{
    if (c >= 2 &&
        g->cells[idx(g, r, c - 1)].symbol == sym &&
        g->cells[idx(g, r, c - 2)].symbol == sym)
    {
        return true;
    }
    if (r >= 2 &&
        g->cells[idx(g, r - 1, c)].symbol == sym &&
        g->cells[idx(g, r - 2, c)].symbol == sym)
    {
        return true;
    }
    return false;
}

// Create a new grid with the specified parameters
grid_t *grid_create(size_t rows, size_t cols, double cell_size,
                    vector_t origin, const char **paths)
{
    grid_t *g = malloc(sizeof(*g));
    g->rows = rows;
    g->cols = cols;
    g->cell = cell_size;
    g->origin = origin;
    g->swap_a = NULL;
    g->swap_b = NULL;
    g->cells = malloc(sizeof(cell_t) * rows * cols);

    // Initialize the cells in the grid
    for (size_t r = 0; r < rows; r++)
    {
        for (size_t c = 0; c < cols; c++)
        {
            cell_t *cp = &g->cells[idx(g, r, c)];
            cp->row = r;
            cp->col = c;
            size_t sym;

            // Randomly select a symbol for the cell
            // Ensure that the symbol does not cause a match with adjacent cells
            do
            {
                sym = (size_t)(rand() % SYMBOL_COUNT);
            } while (causes_match(g, r, c, sym));
            cp->symbol = sym;

            // Create the body for the symbol at the center of the cell
            cp->body = symbol_create(paths[sym],
                                     centre_at(g, r, c),
                                     cell_size);
        }
    }

    return g;
}

// Free the memory allocated for the grid
void grid_free(grid_t *g)
{
    if (!g)
        return;
    for (size_t i = 0; i < g->rows * g->cols; i++)
    {
        body_free(g->cells[i].body);
    }
    free(g->cells);
    free(g);
}

// Get the number of rows and columns in the grid
size_t grid_rows(const grid_t *g) { return g->rows; }
size_t grid_cols(const grid_t *g) { return g->cols; }

// Get the size of a cell in the grid
cell_t *grid_cell(const grid_t *g, size_t r, size_t c) { return (cell_t *)&g->cells[idx(g, r, c)]; }

// Get the cell at a specific pixel position in the grid
cell_t *grid_cell_from_pixel(const grid_t *g, double x, double y)
{
    if (x < g->origin.x || y < g->origin.y)
        return NULL;
    size_t c = (size_t)((x - g->origin.x) / g->cell);
    size_t r = (size_t)((y - g->origin.y) / g->cell);
    if (r >= g->rows || c >= g->cols)
        return NULL;
    return (cell_t *)&g->cells[idx(g, r, c)];
}

// Check if two cells are adjacent in the grid
bool grid_are_adjacent(const cell_t *a, const cell_t *b)
{
    if (!a || !b)
        return false;
    int dr = (int)a->row - (int)b->row;
    int dc = (int)a->col - (int)b->col;
    return (abs(dr) + abs(dc)) == 1;
}

// Swap two cells in the grid
void grid_swap(grid_t *g, cell_t *a, cell_t *b)
{
    if (!a || !b)
        return;
    size_t tmp_s = a->symbol;
    a->symbol = b->symbol;
    b->symbol = tmp_s;
    body_t *tmp_b = a->body;
    a->body = b->body;
    b->body = tmp_b;

    // Calculate the target positions for the swap
    vector_t target_a = centre_at(g, a->row, a->col);
    vector_t target_b = centre_at(g, b->row, b->col);
    vector_t vel_a = vec_subtract(target_a, body_get_centroid(a->body));
    vector_t vel_b = vec_subtract(target_b, body_get_centroid(b->body));

    // Set the velocity of the bodies to move them to their target positions
    // over the duration of the swap
    body_set_velocity(a->body, vec_multiply(1 / SWAP_DURATION, vel_a));
    body_set_velocity(b->body, vec_multiply(1 / SWAP_DURATION, vel_b));

    // Ensure that the swap order is consistent based on the target positions
    if (target_a.x < target_b.x ||
        (target_a.x == target_b.x && target_a.y < target_b.y))
    {
        cell_t *tmp = a;
        a = b;
        b = tmp;
    }
    g->swap_a = a;
    g->swap_b = b;
}

// Check if the grid is currently swapping cells
bool grid_is_swapping(grid_t *g)
{
    cell_t *a = g->swap_a;
    cell_t *b = g->swap_b;
    if (!a || !b)
        return false;
    if (a->symbol == SYM_EMPTY || b->symbol == SYM_EMPTY)
        return false;
    vector_t target_a = centre_at(g, a->row, a->col);
    vector_t target_b = centre_at(g, b->row, b->col);
    vector_t pos_a = body_get_centroid(a->body);
    vector_t pos_b = body_get_centroid(b->body);

    // Check if both bodies are close to their target positions
    if (pos_a.x <= target_a.x && pos_a.y <= target_a.y && pos_b.x >= target_b.x && pos_b.y >= target_b.y)
    {
        return true;
    }
    else
    {
        body_set_velocity(a->body, VEC_ZERO);
        body_set_velocity(b->body, VEC_ZERO);
        body_set_centroid(a->body, centre_at(g, a->row, a->col));
        body_set_centroid(b->body, centre_at(g, b->row, b->col));
        g->swap_a = NULL;
        g->swap_b = NULL;
    }
    return false;
}

// Clear the mask of cells in the grid
void grid_clear_mask(grid_t *g, const bool *mask)
{
    size_t N = g->rows * g->cols;
    for (size_t i = 0; i < N; i++)
    {
        if (mask[i] && g->cells[i].symbol != SYM_EMPTY)
        {
            symbol_destroy(g->cells[i].body);
            g->cells[i].body = NULL;
            g->cells[i].symbol = SYM_EMPTY;
        }
    }
}

// Check if the grid is falling
bool grid_is_falling(grid_t *g)
{
    // Iterate through each cell in the grid
    // and check if any cell is above its target position
    for (size_t r = 0; r < grid_rows(g); r++)
    {
        for (size_t c = 0; c < grid_cols(g); c++)
        {
            cell_t *cell = grid_cell(g, r, c);
            if (cell->symbol != SYM_EMPTY && cell->body != NULL)
            {
                // Get the current position of the cell and its target position
                vector_t pos = body_get_centroid(cell->body);
                vector_t target = centre_at(g, r, c);

                // Check if the cell is not at its target position and is above it
                if (vec_distance(pos, target) > 1.0 && pos.y > target.y)
                {
                    return true;
                }
                else
                {
                    // If the cell is at its target position, reset its velocity and position
                    body_set_centroid(cell->body, target);
                    body_set_velocity(cell->body, VEC_ZERO);
                }
            }
        }
    }
    return false;
}

// Apply gravity to the grid, moving symbols down to fill empty spaces
void grid_apply_gravity(grid_t *g)
{
    // Iterate through each column in the grid
    // and move symbols down to fill empty spaces
    for (size_t c = 0; c < g->cols; c++)
    {
        size_t write = 0;
        for (size_t read = 0; read < g->rows; read++)
        {
            cell_t *src = &g->cells[idx(g, read, c)];
            if (src->symbol == SYM_EMPTY)
            {
                continue;
            }
            cell_t *dst = &g->cells[idx(g, write, c)];
            if (read != write)
            {
                // Move the symbol from src to dst
                dst->symbol = src->symbol;
                dst->body = src->body;
                dst->row = write;
                dst->col = c;

                // Set the body to fall to the new position
                vector_t target = centre_at(g, write, c);
                vector_t current = body_get_centroid(dst->body);
                vector_t velocity = vec_multiply(1 / FALL_DURATION, vec_subtract(target, current));
                body_set_velocity(dst->body, velocity);

                // Reset the source cell
                src->symbol = SYM_EMPTY;
                src->body = NULL;
            }
            write++;
        }

        for (size_t r = write; r < g->rows; r++)
        {
            cell_t *cp = &g->cells[idx(g, r, c)];
            cp->symbol = SYM_EMPTY;
            cp->body = NULL;
        }
    }
}

void grid_refill(grid_t *g, const char **paths)
{
    // Iterate through each column in the grid
    // and fill empty cells with new symbols
    for (size_t c = 0; c < g->cols; c++)
    {
        for (size_t r = g->rows - 1; r >= 0; r--)
        {
            // Check if the cell is empty
            cell_t *cp = &g->cells[idx(g, r, c)];
            if (cp->symbol != SYM_EMPTY)
                break;
            cp->symbol = rand() % SYMBOL_COUNT;
            cp->body = symbol_create(paths[cp->symbol],
                                     centre_at(g, r, c), g->cell);
            cp->row = (size_t)r;
            cp->col = c;
        }
    }
}

// Calculate the distance between two vectors
double vec_distance(vector_t a, vector_t b)
{
    double dx = a.x - b.x;
    double dy = a.y - b.y;
    return sqrt(dx * dx + dy * dy);
}
