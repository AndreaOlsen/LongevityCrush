#ifndef LOGIC_H
#define LOGIC_H
#include <stdbool.h>
#include "grid.h"

/**
 * Scans the grid for horizontal and vertical matches of 3 or more
 * consecutive identical symbols. Marks them in the provided mask.
 *
 * @param g pointer to the grid to scan
 * @param mask a boolean array of size rows * cols; positions set to true if matched
 * @return the total number of matched cells
 */
size_t logic_mark_matches(const grid_t *g, bool *mask);

/**
 * Searches the grid for a possible swap that would result in a match.
 * If found, returns the positions of the two cells that should be swapped.
 *
 * @param g pointer to the grid to scan
 * @param r1 pointer to store the row index of the first cell
 * @param c1 pointer to store the column index of the first cell
 * @param r2 pointer to store the row index of the second cell
 * @param c2 pointer to store the column index of the second cell
 * @return true if a valid move was found; false otherwise
 */
bool logic_find_hint(const grid_t *g,
                     size_t *r1, size_t *c1,
                     size_t *r2, size_t *c2);
#endif
