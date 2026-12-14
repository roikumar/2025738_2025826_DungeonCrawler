#pragma once
// ============================================================================
// Difficulty.h - Module M10: difficulty settings
//
// All balancing numbers live in one table so the game can be made easier or
// harder by changing numbers only, not code. The multipliers are applied when
// enemies are created (DungeonGenerator.h), when loot is rolled (LootTable.h),
// when healing items are used (Actions.h) and when the score is calculated
// (World::score).
// ============================================================================

enum Difficulty { EASY, NORMAL, HARD };

struct DifficultyConfig {
    float enemyHp, enemySpeed, enemyDamage, enemyCount;   // multipliers for enemy stats and number of enemies
    float dropRate, healStrength, scoreMultiplier;        // loot chance, healing power, score bonus
    int startArrows, startHp;                             // what the player starts a run with
};

// Returns the row of the table for the chosen difficulty.
// The array is indexed with the enum value: EASY = 0, NORMAL = 1, HARD = 2.
inline const DifficultyConfig& difficultyConfig(Difficulty d) {
    static const DifficultyConfig table[3] = {
        // hp    speed  dmg   count drop  heal  score  arrows hp
        { 0.75f, 0.8f, 0.8f, 0.8f, 1.3f, 1.2f, 1.0f, 20, 60 },   // EASY
        { 1.0f,  1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.5f, 12, 50 },   // NORMAL
        { 1.5f,  1.2f, 1.3f, 1.3f, 0.6f, 0.8f, 2.0f,  6, 40 },   // HARD
    };
    return table[d];
}

// Text shown in menus and on the leaderboard.
inline const char* difficultyName(Difficulty d) {
    return d == EASY ? "Easy" : d == NORMAL ? "Normal" : "Hard";
}
