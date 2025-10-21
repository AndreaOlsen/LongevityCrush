#include <stdlib.h>
#include "symbol.h"
#include "asset.h"
#include "list.h"
#include "color.h"

static vector_t *symbol_vec_new(double x, double y) {
    vector_t *v = malloc(sizeof(*v));
    *v = (vector_t){x, y};
    return v;
}

// Creates a square symbol body with an image asset at the specified path.
body_t *symbol_create(const char *path, vector_t c, double size)
{
    double h = size * 0.5 * SYMBOL_SCALE_DEFAULT;
    list_t *shape = list_init(SYMBOL_VERTICES, free);

    list_add(shape, symbol_vec_new(c.x - h, c.y - h));
    list_add(shape, symbol_vec_new(c.x + h, c.y - h));
    list_add(shape, symbol_vec_new(c.x + h, c.y + h));
    list_add(shape, symbol_vec_new(c.x - h, c.y + h));

    // Create the body with the defined shape
    body_t *b = body_init(shape, INFINITY, (color_t){0, 0, 0});
    asset_make_image_with_body(path, b);
    return b;
}

// Destroys a symbol body by removing its associated image asset and freeing the body.     
void symbol_destroy(body_t *b)
{
    asset_remove_body(b);
    body_free(b);
}