#include "leaderboard.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Load the leaderboard from a file
leaderboard_t *leaderboard_load(const char *filename)
{
    leaderboard_t *lb = malloc(sizeof(leaderboard_t));
    lb->size = 0;

    FILE *file = fopen(filename, "r");
    if (!file)
    {
        return lb;
    }
    while (fscanf(file, "%31s %zu", lb->entries[lb->size].name, &lb->entries[lb->size].score) == 2) 
    {
        lb->size++;
        if (lb->size >= MAX_ENTRIES) 
        {
            break;
        }
    }
    fclose(file);
    return lb;
}

// Save the leaderboard to a file
void leaderboard_save(const leaderboard_t *lb, const char *filename)
{
    FILE *file = fopen(filename, "w");
    for(size_t i = 0; i < lb->size; i++)
    {
        fprintf(file, "%s %zu\n", lb->entries[i].name, lb->entries[i].score);
    }
    fclose(file);
}

// Add a new entry to the leaderboard
void leaderboard_add(leaderboard_t *lb, const char *name, size_t score)
{
    leaderboard_entry_t new_entry;
    strncpy(new_entry.name, name, MAX_NAME_LEN);
    new_entry.name[MAX_NAME_LEN -1] = '\0';
    new_entry.score = score;

    if (lb->size >= MAX_ENTRIES) 
    {
    // Optional: skip insertion or insert only if better than lowest
        return;
    }
    lb->entries[lb->size] = new_entry;
    lb->size++;

    //sort
    for(size_t i = 0; i < lb->size; i++){
        for(size_t j = i + 1; j < lb->size; j++){
            if(lb->entries[j].score > lb->entries[i].score)
            {
                leaderboard_entry_t temp = lb->entries[i];
                lb->entries[i] = lb->entries[j];
                lb->entries[j] = temp;
            }
        }
    }
}

// Print the leaderboard to the console
void leaderboard_print(const leaderboard_t *lb) 
{
    printf("=== Leaderboard ===\n");
    for (size_t i = 0; i < lb->size; i++) 
    {
        printf("%zu. %s - %zu\n", i + 1, lb->entries[i].name, lb->entries[i].score);
    }
}
