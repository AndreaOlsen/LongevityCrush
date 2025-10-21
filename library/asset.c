#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <assert.h>

#include "asset.h"
#include "asset_cache.h"
#include "color.h"
#include "sdl_wrapper.h"

static list_t *ASSET_LIST = NULL;
const size_t INIT_CAPACITY = 5;

typedef struct asset {
  asset_type_t type;
  SDL_Rect bounding_box;
} asset_t;

typedef struct text_asset {
  asset_t base;
  TTF_Font *font;
  const char *text;
  color_t color;
} text_asset_t;

typedef struct image_asset {
  asset_t base;
  SDL_Texture *texture;
  body_t *body;
} image_asset_t;

/**
 * Allocates memory for an asset with the given parameters.
 *
 * @param ty the type of the asset
 * @param bounding_box the bounding box containing the location and dimensions
 * of the asset when it is rendered
 * @return a pointer to the newly allocated asset
 */
static asset_t *asset_init(asset_type_t ty, SDL_Rect bounding_box) {
  // This is a fancy way of malloc'ing space for an `image_asset_t` if `ty` is
  // ASSET_IMAGE, and `text_asset_t` otherwise.
  if (ASSET_LIST == NULL) {
    ASSET_LIST = list_init(INIT_CAPACITY, (free_func_t)asset_destroy);
  }
  asset_t *new =
      malloc(ty == ASSET_IMAGE ? sizeof(image_asset_t) : sizeof(text_asset_t));
  assert(new);
  new->type = ty;
  new->bounding_box = bounding_box;
  return new;
}

void asset_make_image_with_body(const char *filepath, body_t *body) {
  // compute the box each frame from the body
  SDL_Rect bbox = sdl_get_body_bounding_box(body);

  image_asset_t *img_asset = (image_asset_t *)asset_init(ASSET_IMAGE, bbox);
  img_asset->texture = asset_cache_obj_get_or_create(ASSET_IMAGE, filepath);
  img_asset->body = body;
  list_add(ASSET_LIST, img_asset);
}

void asset_make_image(const char *filepath, SDL_Rect bounding_box) {
  image_asset_t *img_asset =
      (image_asset_t *)asset_init(ASSET_IMAGE, bounding_box);
  img_asset->texture = asset_cache_obj_get_or_create(ASSET_IMAGE, filepath);
  img_asset->body = NULL;
  list_add(ASSET_LIST, img_asset);
}

void asset_make_text(const char *filepath, SDL_Rect bounding_box,
                     const char *text, color_t color) {
  text_asset_t *txt_asset =
      (text_asset_t *)asset_init(ASSET_TEXT, bounding_box);
  txt_asset->font = asset_cache_obj_get_or_create(ASSET_TEXT, filepath);
  txt_asset->text = text;
  txt_asset->color = color;
  list_add(ASSET_LIST, txt_asset);
}

void asset_reset_asset_list() {
  if (ASSET_LIST != NULL) {
    list_free(ASSET_LIST);
  }
  ASSET_LIST = list_init(INIT_CAPACITY, (free_func_t)asset_destroy);
}

list_t *asset_get_asset_list() { return ASSET_LIST; }

void asset_remove_body(body_t *body) {
  if (ASSET_LIST == NULL) {
    return;
  }
  for (size_t i = 0; i < list_size(ASSET_LIST);) {
    asset_t *a = list_get(ASSET_LIST, i);
    if (a->type == ASSET_IMAGE) {
      image_asset_t *img = (image_asset_t *)a;
      if (img->body == body) {
        // remove & destroy
        asset_t *removed = list_remove(ASSET_LIST, i);
        asset_destroy(removed);
        continue;
      }
    }
    i++;
  }
}

void asset_render(asset_t *asset) {
  assert(asset);

  switch (asset->type) {
  case ASSET_IMAGE: {
    image_asset_t *img = (image_asset_t *)asset;
    SDL_Rect dst = img->base.bounding_box;

    if (img->body != NULL) {
      dst = sdl_get_body_bounding_box(img->body);
    }

    sdl_render_image(img->texture, &dst);
    break;
  }
  case ASSET_TEXT: {
    text_asset_t *txt = (text_asset_t *)asset;
    SDL_Color col = {(Uint8)round(txt->color.red * 255),
                     (Uint8)round(txt->color.green * 255),
                     (Uint8)round(txt->color.blue * 255), 255};
    render_text_with_font(txt->font, txt->text, txt->base.bounding_box, col);
    break;
  }
  }
}

void asset_destroy(asset_t *asset) { free(asset); }