#include <stdlib.h>
#include <time.h>
#include <stdbool.h>
#include <string.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#include <emscripten/emscripten.h>
#include <assert.h>
#include "asset.h"
#include "asset_cache.h"
#include "grid.h"
#include "logic.h"
#include "list.h"
#include "sdl_wrapper.h"
#include "state.h"
#include "leaderboard.h"

// Constants
const vector_t MIN = {0, 0};
const vector_t MAX = {800, 600};

// Grid parameters
size_t ROW = 8;
size_t COLUMN = 8;
double CELL = 64.0;

// Animation durations
const double FALL_DURATION = 0.5;
const double SWAP_DURATION = 0.25;

// Symbol scaling
const double SYMBOL_SCALE_DEFAULT = 0.85;

// Candy paths
static const char *CANDY_PATHS[] = {
    "assets/candy_1.png", "assets/candy_2.png",
    "assets/candy_3.png", "assets/candy_4.png",
    "assets/candy_5.png", "assets/candy_6.png",
    "assets/candy_7.png"};

const size_t SYMBOL_COUNT = sizeof(CANDY_PATHS) / sizeof *CANDY_PATHS;
const size_t SYM_EMPTY = SYMBOL_COUNT;

// Assets file path
const char *FONT = "assets/Roboto-Regular.ttf";
const char *BGM = "assets/background_music.mp3";
const char *SOUND_EFFECT = "assets/icon_shift_sound.mp3";

// Font and text constants
const size_t CLOCK_FONT_SIZE = 20;
const vector_t CLOCK_POSITION = {400, 0};
const vector_t SCORE_POSITION = {200, 0};
const vector_t TEXT_SIZE = {100, 50};
double TIME_END = 300.0;

const size_t TARGET_POINTS = 100;

// Hint paramters
const double HINT_DELAY = 10.0;

// Text colors
const color_t BLACK = (color_t){0, 0, 0};
static const color_t WHITE = {1.0, 1.0, 1.0};

//Misc
const size_t SCORE_SIZE = 50;

// Instruction screen constants
static const int INFO_X = 50;
static const int INFO_Y = 50;
static const int INFO_LINE_SPACING = 40;
static const char *INSTRUCTION_LINES[] = {
    "How to play: Longevity Crush",
    " ",
    "1) Earn 100 points by matching 3+ symbols in a row or column",
    "before time runs out.",
    " ",
    "2) Swap two adjacent symbols by clicking them:",
    " ",
    "3) Press [1], [2], or [3] to select difficulty:",
    "[1] Easy",
    "[2] Medium",
    "[3] Hard",
    " ",
    "Press [SPACE] to begin."};

// Start screen constants
static const char *START_LINES[] = {
    "Longevity Crush",
    "Press [SPACE] to continue"};

// End game messages
static const char *WINNER_LINES[] = {
    "You won! =) ",
    "Press [SPACE] to continue"};
static const char *LOSER_LINES[] = {
    "You lost... =(",
    "Press [SPACE] to continue",
};

// Screen states
typedef enum screen
{
  SCREEN_START,
  SCREEN_INSTRUCTIONS,
  SCREEN_GAME,
  SCREEN_END,
  SCREEN_LEADERBOARD
} screen_t;

// Game state
struct state
{
  grid_t *grid;

  // mouse interaction
  cell_t *selected;
  bool prev_mouse;

  // game state
  bool need_settle;
  score_t *score;
  bool game_over;
  bool game_over_handled;
  bool win_status;
  bool gravity_applied;
  bool rendered;
  size_t difficulty;

  // screen state
  screen_t screen;

  // game clock
  uint32_t t0, game_t0;
  double time_elapsed;
  double elapsed_since_match; // hint
  s_clock_t *clock;

  // sounds
  Mix_Music *bgm;
  Mix_Chunk *sound_effect;
  bool terminate_sound;
};

// Clock structure
struct s_clock
{
  SDL_Texture *text_texture;
  SDL_Rect *text_size;
  TTF_Font *font;
  char *str_time;
  double time;
  double last_text_change;
};

// Score structure
struct score
{
  SDL_Texture *text_texture;
  SDL_Rect *text_size;
  TTF_Font *font;
  char *str_score;
  size_t points;
};

EMSCRIPTEN_KEEPALIVE
void syncfs_done(void)
{
  printf("Filesystem sync complete!\n");
}

// Check if the game has ended
bool check_end_game(state_t *s)
{
  if (s->clock->time <= 0)
  {
    s->win_status = false;
    s->game_over = true;
    return true;
  }
  if (s->score->points >= TARGET_POINTS){
    s->win_status = true;
    s->game_over = true;
    return true;
  }
  return false;
}

// Initialize the clock
s_clock_t *clock_init()
{
  s_clock_t *clock = malloc(sizeof(s_clock_t));
  assert(clock != NULL);
  clock->font = TTF_OpenFont(FONT, CLOCK_FONT_SIZE);
  assert(clock->font != NULL);
  clock->time = TIME_END;
  clock->last_text_change = 0.0;
  clock->text_size = sdl_get_rect(CLOCK_POSITION.x, CLOCK_POSITION.y, TEXT_SIZE.x, TEXT_SIZE.y);
  clock->str_time = malloc(SCORE_SIZE * sizeof(char));
  return clock;
}

// Initialize the score
score_t *score_init()
{
  score_t *score = malloc(sizeof(score_t));
  assert(score != NULL);
  score->points = 0;
  score->font = TTF_OpenFont(FONT, CLOCK_FONT_SIZE);
  assert(score->font != NULL);
  score->text_size = sdl_get_rect(SCORE_POSITION.x, SCORE_POSITION.y, TEXT_SIZE.x, TEXT_SIZE.y); // change position
  score->str_score = malloc(SCORE_SIZE * sizeof(char));
  return score;
}

void key_setting(char key, key_event_type_t type, double held_time,
                 void *state)
{
  state_t *s = (state_t *)state;
  if (type == KEY_PRESSED && key == SPACE_BAR && s->screen != SCREEN_GAME)
  {
    s->screen = (s->screen + 1) % 5;
  }
  else if (type == KEY_PRESSED && s->screen != SCREEN_GAME)
  {
    if (key == '1')
    {
      s->difficulty = 1; // Easy
    }
    else if (key == '2')
    {
      s->difficulty = 2; // Medium
    }
    else if (key == '3')
    {
      s->difficulty = 3; // Hard
    }
  }
}

// Handle mouse clicks to swap cells
static void click(state_t *s, int x, int y)
{
  cell_t *c = grid_cell_from_pixel(s->grid, x, MAX.y - y);
  if (!c || c->symbol == SYM_EMPTY)
  {
    return;
  }

  if (!s->selected)
  {
    s->selected = c;
    return;
  }
  if (grid_are_adjacent(s->selected, c))
  {
    grid_swap(s->grid, s->selected, c);
    s->need_settle = true;
  }
  s->selected = NULL;
}

// Render an array of text lines to the screen
void display_text_screen(char **string, size_t line_count)
{

  asset_reset_asset_list();
  for (size_t i = 0; i < line_count; i++)
  {
    size_t len_line = strlen(string[i]);
    SDL_Rect box = {
        .x = INFO_X,
        .y = INFO_Y + (int)(i * INFO_LINE_SPACING),
        .w = 10 * len_line,
        .h = INFO_LINE_SPACING};
    asset_make_text(FONT, box,
                    string[i],
                    WHITE);
  }
  list_t *assets = asset_get_asset_list();
  for (size_t i = 0; i < list_size(assets); i++)
  {
    asset_render(list_get(assets, i));
  }
}

// Display the leaderboard
void display_leaderboard(state_t *s)
{
  leaderboard_t *lb = leaderboard_load("/persistent/leaderboard.txt");
  if (s->win_status)
  {
    const char *name = emscripten_run_script_string("prompt('Enter your name: ');");
    leaderboard_add(lb, name, s->score->points);
    leaderboard_save(lb, "/persistent/leaderboard.txt");
  }

  EM_ASM(
      FS.syncfs(false, function(err) {
      if (err) console.error(err);
      else console.log('Leaderboard saved to IndexedDB!'); }););

  leaderboard_print(lb);
  free(lb);
}

// Run the game logic
bool game_run(state_t *s)
{
  double dt = time_since_last_tick();

  // Update the grid and bodies
  size_t rows = grid_rows(s->grid), cols = grid_cols(s->grid);
  for (size_t r = 0; r < rows; r++)
  {
    for (size_t c = 0; c < cols; c++)
    {
      cell_t *cell = grid_cell(s->grid, r, c);
      if (cell->body != NULL)
      {
        vector_t v = body_get_velocity(cell->body);
        vector_t pos = body_get_centroid(cell->body);
        body_set_centroid(cell->body, vec_add(pos, vec_multiply(dt, v)));
      }
    }
  }

  // Update the clock and score
  s_clock_t *clock = s->clock;
  clock->time -= dt;
  sprintf(clock->str_time, "Clock: %d", (int)(clock->time));
  clock->text_texture = get_text_texture(clock->font, clock->str_time, BLACK);
  score_t *score_struct = s->score;
  sprintf(score_struct->str_score, "Score: %d", (int)(score_struct->points));
  score_struct->text_texture = get_text_texture(score_struct->font, score_struct->str_score, BLACK);

  int mx, my;
  Uint32 btn = SDL_GetMouseState(&mx, &my);
  bool down = btn & SDL_BUTTON(SDL_BUTTON_LEFT);

  // Handle mouse clicks and hints
  if (s->elapsed_since_match < HINT_DELAY)
  {
    s->elapsed_since_match += dt;
  }
  else
  {
    // Check for a hint if no match has been made recently
    size_t r1, c1, r2, c2;
    if (logic_find_hint(s->grid, &r1, &c1, &r2, &c2))
    {
      printf("Hint: swap (%zu,%zu) with (%zu,%zu)\n",
             ROW - r1, c1 + 1, ROW - r2, c2 + 1);
    }
    else
    {
      printf("No one-step match avalable -- try to makes some moves?\n");
    }
    s->elapsed_since_match = 0.0;
  }
  if (down && !s->prev_mouse)
  {
    s->elapsed_since_match = 0.0;
    click(s, mx, my);
  }
  s->prev_mouse = down;

  // Handle grid settling after a swap (gravity, refill, etc.)
  if (s->need_settle && !down)
  {
    if (!s->gravity_applied)
    {
      // If cells are swapping, wait for the swap to finish
      bool swapping = grid_is_swapping(s->grid);

      if (!swapping)
      {
        // Check for matches and apply gravity
        size_t rows = grid_rows(s->grid), cols = grid_cols(s->grid);
        bool *mask = malloc(rows * cols * sizeof(bool));
        size_t n = logic_mark_matches(s->grid, mask);
        if (n > 0)
        {
          // If matches are found, add score and clear them
          Mix_PlayChannel(-1, s->sound_effect, 0);
          s->score->points += n;
          grid_clear_mask(s->grid, mask);

          // Apply gravity to the grid
          grid_apply_gravity(s->grid);
          s->gravity_applied = true;
        }
        else
        {
          s->need_settle = false;
        }
        free(mask);
      }
    }
    else
    {
      // If gravity has been applied, check if the grid is still falling
      bool falling = grid_is_falling(s->grid);

      if (!falling)
      {
        s->gravity_applied = false;
        grid_refill(s->grid, CANDY_PATHS);
        s->need_settle = true;
      }
    }
  }

  // Check for termination conditions
  if (check_end_game(s))
  {
    Mix_PlayChannel(-1, s->sound_effect, 0);
    s->screen = SCREEN_END;
  }

  // Render the game state
  sdl_clear();
  list_t *assets = asset_get_asset_list();
  for (size_t i = 0; i < list_size(assets); i++)
    asset_render(list_get(assets, i));
  SDL_RenderCopy(sdl_get_renderer(), score_struct->text_texture, NULL, score_struct->text_size);
  SDL_RenderCopy(sdl_get_renderer(), clock->text_texture, NULL, clock->text_size);
  sdl_show();
  return false;
}

// Initialize SDL_mixer for sounds
void sound_init(state_t *s)
{
  // Request both OGG and MP3 support
  int flags = MIX_INIT_OGG | MIX_INIT_MP3;
  if ((Mix_Init(flags) & flags) != flags)
  {
    fprintf(stderr, "Mix_Init failed: %s\n", Mix_GetError());
  }
  // Open the audio device
  if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0)
  {
    fprintf(stderr, "Mix_OpenAudio error: %s\n", Mix_GetError());
  }

  // Load the background music and sound effect
  s->bgm = Mix_LoadMUS(BGM);
  if (!s->bgm)
    fprintf(stderr, "Load BGM error: %s\n", Mix_GetError());
  else
    Mix_PlayMusic(s->bgm, -1);
  s->sound_effect = Mix_LoadWAV(SOUND_EFFECT);
  if (!s->sound_effect)
    fprintf(stderr, "Load sound effect error: %s\n", Mix_GetError());
}

state_t *emscripten_init()
{
  EM_ASM(
      FS.mkdir('/persistent');
      FS.mount(IDBFS, {}, '/persistent');
      FS.syncfs(true, function(err) {
        if (err) console.error(err);
        else ccall('syncfs_done', null, [], []); }););

  sdl_init(MIN, MAX);
  asset_cache_init();
  srand((unsigned)time(NULL));
  TTF_Init();
  sdl_on_key(key_setting);
  state_t *s = malloc(sizeof(*s));
  s->grid = NULL;
  s->selected = NULL;
  s->prev_mouse = false;
  s->need_settle = false;
  s->screen = SCREEN_START;
  s->game_over = false;
  s->game_over_handled = false;
  s->clock = clock_init();
  s->score = score_init();
  s->rendered = false;
  s->win_status = false;
  s->gravity_applied = false;
  s->elapsed_since_match = 0.0;
  s->bgm = NULL;
  s->sound_effect = NULL;
  s->difficulty = 1; // Default difficulty
  sound_init(s);
  s->terminate_sound = false;
  return s;
}

bool emscripten_main(state_t *s)
{
  sdl_on_key(key_setting);
  switch (s->screen)
  {
  case (SCREEN_START):
  {
    display_text_screen((char **)START_LINES, sizeof(START_LINES) / sizeof(*START_LINES));
    break;
  }
  case (SCREEN_INSTRUCTIONS):
  {
    display_text_screen((char **)INSTRUCTION_LINES, sizeof(INSTRUCTION_LINES) / sizeof(*INSTRUCTION_LINES));
    break;
  }
  case (SCREEN_GAME):
  {
    // Initialize the grid according to the difficulty level
    if (!s->rendered)
    {
      if (s->difficulty == 1)
      {
        ROW = 8;
        COLUMN = 8;
        s->clock->time = TIME_END;
      }
      else if (s->difficulty == 2)
      {
        ROW = 10;
        COLUMN = 10;
        s->clock->time = TIME_END / 2.0;
      }
      else if (s->difficulty == 3)
      {
        ROW = 12;
        COLUMN = 12;
        s->clock->time = TIME_END / 4.0;
      }
      CELL = (MAX.y - 100) / ROW; // Adjust cell size based on the number of rows
      vector_t origin = {(MAX.x - COLUMN * CELL) / 2.0, (MAX.y - ROW * CELL) / 2.0};
      s->grid = grid_create(ROW, COLUMN, CELL, origin, CANDY_PATHS);
      s->rendered = true;
    }
    return game_run(s);
  }
  case SCREEN_END:
  {
    if (s->win_status)
    {
      display_text_screen((char **)WINNER_LINES, sizeof(WINNER_LINES) / sizeof(*WINNER_LINES));
    }
    else
    {
      display_text_screen((char **)LOSER_LINES, sizeof(LOSER_LINES) / sizeof(*LOSER_LINES));
    }
    if (!s->terminate_sound)
    {
      Mix_PlayChannel(-1, s->sound_effect, 0);
      s->terminate_sound = true;
    }
      
    break;
  }
  case SCREEN_LEADERBOARD:
  {
    if (s->game_over)
    {
      display_leaderboard(s);
      // reset game
      s->game_over = false;
      s->screen = SCREEN_START;

      s->score->points = 0;
      s->clock->time = TIME_END;

      TTF_CloseFont(s->clock->font);
      SDL_DestroyTexture(s->clock->text_texture);
      free(s->clock->str_time);
      free(s->clock->text_size);
      free(s->clock);
      s->clock = clock_init();

      SDL_DestroyTexture(s->score->text_texture);
      free(s->score->str_score);
      free(s->score->text_size);
      free(s->score);
      s->score = score_init();

      grid_free(s->grid);
      s->grid = NULL;
      s->rendered = false;
      s->win_status = false;
      s->need_settle = true;
    }
    break;
  }
  default:
  {
    break;
  }
  }
  return false;
}

void emscripten_free(state_t *s)
{
  list_free(asset_get_asset_list());
  grid_free(s->grid);
  asset_cache_destroy();
  free(s->clock->str_time);
  free(s->clock->text_size);
  free(s->score->str_score);
  free(s->score->text_size);
  TTF_CloseFont(s->clock->font);
  TTF_Quit();
  Mix_FreeMusic(s->bgm);
  Mix_FreeChunk(s->sound_effect);
  Mix_CloseAudio();

  free(s->clock);
  free(s);
}