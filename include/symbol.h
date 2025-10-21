#ifndef SYMBOL_H
#define SYMBOL_H
#include "vector.h"
#include "body.h"

/**
 * Number of vertices for a square symbol shape.
 */
enum { SYMBOL_VERTICES = 4 };

/**
 * Default visual scaling factor applied to symbol images.
 */
extern const double SYMBOL_SCALE_DEFAULT;

/**
 * Creates a square symbol body with an image asset at the specified path.
 *
 * @param path the file path to the image asset
 * @param centre the center coordinate of the symbol
 * @param size the width and height of the symbol
 * @return a pointer to the newly created body
 */
body_t *symbol_create(const char *path, vector_t centre, double size);

/**
 * Removes the image asset from the body and frees the body itself.
 *
 * @param b the symbol body to destroy
 */
void symbol_destroy(body_t *b);

#endif
