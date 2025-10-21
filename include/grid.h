#ifndef GRID_H
#define GRID_H
#include <stdbool.h>
#include <stddef.h>
#include "vector.h"
#include "body.h"

extern const size_t SYM_EMPTY;
extern const size_t SYMBOL_COUNT;
extern const double FALL_DURATION;
extern const double SWAP_DURATION;

typedef struct cell
{
    size_t row;
    size_t col;
    size_t symbol; // Index of the symbol in the asset paths array
    body_t *body; // Body representing the symbol in the grid
} cell_t;

typedef struct grid grid_t;

/**
 * Creates a new grid with random symbols placed without causing initial matches.
 *
 * @param rows the number of rows in the grid
 * @param cols the number of columns in the grid
 * @param cell_size the width and height of each cell
 * @param origin the top-left corner of the grid
 * @param paths an array of file paths for symbol images
 * @return a pointer to the newly created grid
 */
grid_t *grid_create(size_t rows, size_t cols, double cell_size,
                    vector_t origin, const char **asset_paths);

/**
 * Frees all memory associated with a grid.
 *
 * @param g the grid to free
 */                    
void grid_free(grid_t *g);

/**
 * Returns the number of rows in the grid.
 *
 * @param g the grid
 * @return the number of rows
 */
size_t grid_rows(const grid_t *g);

/**
 * Returns the number of columns in the grid.
 *
 * @param g the grid
 * @return the number of columns
 */
size_t grid_cols(const grid_t *g);

/**
 * Gets a pointer to the cell at a specific row and column.
 *
 * @param g the grid
 * @param r the row index
 * @param c the column index
 * @return a pointer to the cell
 */
cell_t *grid_cell(const grid_t *g, size_t r, size_t c);

/**
 * Gets a cell based on a screen pixel coordinate.
 *
 * @param g the grid
 * @param x the x-coordinate
 * @param y the y-coordinate
 * @return a pointer to the cell, or NULL if out of bounds
 */
cell_t *grid_cell_from_pixel(const grid_t *g, double x, double y);

/**
 * Checks whether two cells are adjacent (vertically or horizontally).
 *
 * @param a first cell
 * @param b second cell
 * @return true if they are adjacent
 */
bool grid_are_adjacent(const cell_t *a, const cell_t *b);

/**
 * Swaps two cells in the grid with animation.
 *
 * @param g the grid
 * @param a the first cell
 * @param b the second cell
 */
void grid_swap(grid_t *g, cell_t *a, cell_t *b);

/**
 * Checks whether a swap animation is still in progress.
 *
 * @param g the grid
 * @return true if the swap is still ongoing
 */
bool grid_is_swapping(grid_t *g);


/**
 * Clears cells in the grid based on a boolean mask.
 *
 * @param g the grid
 * @param mask a boolean array of size rows * cols marking cells to clear
 */
void grid_clear_mask(grid_t *g, const bool *mask);

/**
 * Applies gravity to make symbols fall into empty cells.
 *
 * @param g the grid
 */
void grid_apply_gravity(grid_t *g);

/**
 * Refills empty cells in the grid with new symbols from the top.
 *
 * @param g the grid
 * @param paths image paths for each symbol
 */
void grid_refill(grid_t *g, const char **asset_paths);

/**
 * Checks whether any symbol is still falling.
 *
 * @param g the grid
 * @return true if any symbol is falling
 */
bool grid_is_falling(grid_t *g);

/**
 * Returns the center coordinate of a grid cell.
 *
 * @param g the grid
 * @param r row index
 * @param c column index
 * @return the center vector
 */
vector_t centre_at(const grid_t *g, size_t r, size_t c);

/**
 * Computes the distance between two vectors.
 *
 * @param a first vector
 * @param b second vector
 * @return the Euclidean distance
 */
double vec_distance(vector_t a, vector_t b);

#endif
