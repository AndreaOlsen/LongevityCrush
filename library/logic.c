#include <string.h>
#include <stdlib.h>
#include "logic.h"
#include "grid.h"

// Mark matches in the grid and return the number of marked cells
size_t logic_mark_matches(const grid_t *g, bool *mask)
{
    size_t rows = grid_rows(g), cols = grid_cols(g), marked = 0;
    memset(mask, 0, rows * cols * sizeof(bool));

    // Check for horizontal matches
    for (size_t r = 0; r < rows; r++)
    {
        size_t run = 1;
        for (size_t c = 1; c <= cols; c++)
        {   
            // Check the current cell and the previous cell in the row
            size_t cur = (c < cols) ? grid_cell(g, r, c)->symbol : SYM_EMPTY;
            size_t prev = grid_cell(g, r, c - 1)->symbol;

            // If the current cell matches the previous one and is not empty
            // increase the run length
            if (c < cols && cur == prev && cur != SYM_EMPTY)
            {
                run++;
            }
            else
            {
                // If the run length is 3 or more, mark the cells
                if (run >= 3 && prev != SYM_EMPTY)
                {
                    for (size_t k = 0; k < run; k++)
                    {
                        mask[r * cols + c - 1 - k] = true;
                    }
                }
                run = 1;
            }
        }
    }

    // Check for vertical matches
    for (size_t c = 0; c < cols; c++)
    {
        size_t run = 1;
        for (size_t r = 1; r <= rows; r++)
        {
            // Check the current cell and the previous cell in the column
            size_t cur = (r < rows) ? grid_cell(g, r, c)->symbol : SYM_EMPTY;
            size_t prev = grid_cell(g, r - 1, c)->symbol;
            if (r < rows && cur == prev && cur != SYM_EMPTY)
            {
                run++;
            }
            else
            {
                // If the run length is 3 or more, mark the cells
                // in the column
                if (run >= 3 && prev != SYM_EMPTY)
                {
                    for (size_t k = 0; k < run; k++)
                    {
                        mask[(r - 1 - k) * cols + c] = true;
                    }
                }
                run = 1;
            }
        }
    }

    // Count the number of marked cells
    for (size_t i = 0; i < rows * cols; i++)
        if (mask[i])
            marked++;
    return marked;
}

bool logic_find_hint(const grid_t *g,
                     size_t *r1, size_t *c1,
                     size_t *r2, size_t *c2)
{
    const size_t rows = grid_rows(g);
    const size_t cols = grid_cols(g);
    bool *mask = (bool *)malloc(rows * cols * sizeof(bool));
    if (!mask)
        return false;

    // Iterate through each cell in the grid
    // and check for adjacent cells that can be swapped
    for (size_t r = 0; r < rows; r++)
    {
        for (size_t c = 0; c < cols; c++)
        {
            cell_t *cur = grid_cell((grid_t *)g, r, c);
            if (c + 1 < cols)
            {
                cell_t *nbr = grid_cell((grid_t *)g, r, c + 1);

                // Check if the current cell and the neighbor cell are different
                if (cur->symbol != nbr->symbol)
                {
                    grid_swap((grid_t *)g, cur, nbr);

                    // Check if swapping creates a match
                    if (logic_mark_matches(g, mask) > 0)
                    {
                        *r1 = r;
                        *c1 = c;
                        *r2 = r;
                        *c2 = c + 1;
                        grid_swap((grid_t *)g, cur, nbr);
                        free(mask);
                        return true;
                    }
                    grid_swap((grid_t *)g, cur, nbr);
                }
            }
            if (r + 1 < rows)
            {
                cell_t *nbr = grid_cell((grid_t *)g, r + 1, c);

                // Check if the current cell and the neighbor cell are different
                if (cur->symbol != nbr->symbol)
                {
                    grid_swap((grid_t *)g, cur, nbr);
                    
                    // Check if swapping creates a match
                    if (logic_mark_matches(g, mask) > 0)
                    {
                        *r1 = r;
                        *c1 = c;
                        *r2 = r + 1;
                        *c2 = c;
                        grid_swap((grid_t *)g, cur, nbr);
                        free(mask);
                        return true;
                    }
                    grid_swap((grid_t *)g, cur, nbr);
                }
            }
        }
    }

    free(mask);
    return false;
}