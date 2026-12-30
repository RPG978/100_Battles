#pragma once

// Shared statistics used by players, enemies, and equipment.
// Values default to zero to ensure predictable initialization.
struct Stats
{
    int health = 0;
    int attack = 0;
    int defense = 0;
};

// Prints the statistics in a human-readable format.
void printStats(const Stats& stats);