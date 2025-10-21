#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <assert.h>

#include "asset_cache.h"
#include "list.h"
#include "sdl_wrapper.h"

static list_t *ASSET_CACHE;

const size_t FONT_SIZE = 18;
const size_t INITIAL_CAPACITY = 5;

typedef struct {
  asset_type_t type;
  const char *filepath;
  void *obj;
} entry_t;

static void asset_cache_free_entry(entry_t *entry) {
  switch (entry->type) {
  case (ASSET_TEXT): {
    // For text assets, close the TTF font handle
    TTF_Font *font_obj = (TTF_Font *)entry->obj;
    TTF_CloseFont(font_obj);
    break;
  }
  case (ASSET_IMAGE): {
    // For image assets, destroy the SDL texture
    SDL_Texture *tex_obj = (SDL_Texture *)entry->obj;
    SDL_DestroyTexture(tex_obj);
    break;
  }
  default: {
    break;
  }
  }

  free(entry);
}

void asset_cache_init() {
  ASSET_CACHE =
      list_init(INITIAL_CAPACITY, (free_func_t)asset_cache_free_entry);
}

void asset_cache_destroy() { list_free(ASSET_CACHE); }

entry_t *check_filepath_cached(const char *filepath) {
  if (filepath == NULL) {
    return NULL;
  }
  for (size_t i = 0; i < list_size(ASSET_CACHE); i++) {
    entry_t *entry = (entry_t *)list_get(ASSET_CACHE, i);
    if (entry->filepath != NULL) {
      if (!strcmp(entry->filepath, filepath)) {
        return list_get(ASSET_CACHE, i);
      }
    }
  }
  return NULL;
}

void *asset_cache_obj_get_or_create(asset_type_t ty, const char *filepath) {
  // Check if we already have this filepath cached
  entry_t *filepath_cached = check_filepath_cached(filepath);
  if (filepath_cached != NULL) {
    assert(filepath_cached->type == ty);
  } else {
    switch (ty) {
    case (ASSET_TEXT): {
      // Load font at predefined size
      TTF_Font *font = TTF_OpenFont(filepath, FONT_SIZE);
      assert(font != NULL);
      entry_t *new_entry = malloc(sizeof(entry_t));
      assert(new_entry);
      new_entry->type = ty;
      new_entry->filepath = filepath;
      new_entry->obj = font;
      list_add(ASSET_CACHE, new_entry);
      return font;
    }
    case (ASSET_IMAGE): {
      // Load texture via SDL wrapper
      SDL_Texture *texr = sdl_get_image_texture(filepath);

      // Create a new cache entry for this asset
      entry_t *new_entry = malloc(sizeof(entry_t));
      assert(new_entry);
      new_entry->type = ty;
      new_entry->filepath = filepath;
      new_entry->obj = texr;
      list_add(ASSET_CACHE, new_entry);
      return texr;
    }
    default:
      return NULL;
    }
  }
  return filepath_cached->obj;
}
