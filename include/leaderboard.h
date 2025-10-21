#ifndef LEADERBOARD_H
#define LEADERBOARD_H

#include <stddef.h>

#define MAX_NAME_LEN 32
#define MAX_ENTRIES 10

/**
 * Represents a single leaderboard entry.
 */
typedef struct {
    char name[MAX_NAME_LEN];
    size_t score;
} leaderboard_entry_t;

/**
 * Represents the leaderboard containing multiple entries.
 */
typedef struct {
    leaderboard_entry_t entries[MAX_ENTRIES];
    size_t size;
} leaderboard_t;

/**
 * Loads leaderboard data from a file.
 *
 * @param filename the path to the file to load from
 * @return a pointer to a dynamically allocated leaderboard_t structure.
 *         The returned pointer must be freed by the caller using free().
 */
leaderboard_t *leaderboard_load(const char *filename);

/**
 * Saves the current leaderboard data to a file.
 *
 * @param lb pointer to the leaderboard to save
 * @param filename the path to the file to write to
 */
void leaderboard_save(const leaderboard_t *lb, const char *filename);


/**
 * Adds a new score to the leaderboard.
 * If the leaderboard is full, the score is only added if it is higher
 * than one of the existing scores.
 *
 * @param lb pointer to the leaderboard
 * @param name name of the player
 * @param score the score to be added
 */
void leaderboard_add(leaderboard_t *lb, const char *name, size_t score);

/**
 * Prints the leaderboard to standard output.
 *
 * @param lb pointer to the leaderboard to print
 */
void leaderboard_print(const leaderboard_t *lb); 

#endif
