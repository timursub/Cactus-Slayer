#ifndef TYPES_HPP
#define TYPES_HPP

#include <cmath>
#include <cstdlib>

// Grid Position
struct Position {
    int x;
    int y;

    bool operator==(const Position& other) const {
        return x == other.x && y == other.y;
    }
};

// Mushroom Types
enum MushroomType {
    MSH_HP,          // +1 HP
    MSH_SHIELD,      // Shield duration
    MSH_KILL_CACTUS  // Kills a random cactus
};

// Storage Keys & Positions
typedef enum {
    STORAGE_POS_HISCORE = 0,
    STORAGE_POS_FLOWERS = 1,
    STORAGE_POS_CONTROL_MODE = 8
} StoragePosition;

enum StorageKey {
    STORAGE_HIGHEST_SCORE = 0,
    STORAGE_SHIELD_LVL    = 1,
    STORAGE_HP_MUSH_LVL   = 2,
    STORAGE_KILL_MUSH_LVL = 3,
    STORAGE_SPAWN_RATE_LVL= 4,
    STORAGE_PLAYER_HP_LVL = 5,
    STORAGE_KNIFE_LVL     = 6
};

// Game Status Enums
enum GameState {
    STATE_PLAYING,
    STATE_GAME_OVER
};

enum AppScene {
    SCENE_MAIN_MENU,
    SCENE_GAME,
    SCENE_UPGRADES
};

// Saved as a number. 0 must stay the default: it is what an older save.data reads as.
enum ControlMode {
    CONTROL_KEYS  = 0,
    CONTROL_TOUCH = 1,
    CONTROL_SWIPE = 2
};

// Entity Data Structures
struct Knife {
    Position pos;
};

struct Mushroom {
    Position pos;
    MushroomType type;
};

struct PlayerUpgrades {
    int shieldLvl = 0;
    int hpMushroomLvl = 0;
    int killMushroomLvl = 0;
    int mushSpawnRateLvl = 0;
    int playerHpLvl = 0;
    int knifeLvl = 0;
};

// Layout of save.data. Field order is the file format: totalFlowers must stay
// at STORAGE_POS_FLOWERS, because main.cpp also writes that slot directly.
// Add new fields at the end, so older and shorter files still load.
struct SaveData {
    int highestScore = 0;
    int totalFlowers = 0;
    PlayerUpgrades upgrades;
    int controlMode = CONTROL_KEYS; // At STORAGE_POS_CONTROL_MODE
};
static_assert(sizeof(SaveData) == (STORAGE_POS_CONTROL_MODE + 1) * sizeof(int), "controlMode must be the last slot");

struct GameContext {
    Position hero = {1, 1};
    int score = 0;
    int flowers = 0;
    int hp = 5;
    int dashCharges = 3;
    int availableKnives = 1;
    int maxKnives = 1;
    float shieldEndTime = 0.0f;
    GameState state = STATE_PLAYING;
    int consecutiveEmptyMoves = 0;
    int cellVariants[3][3] = {};
    
    // Streak & Grace
    int streakKills = 0;
    float streakMultiplier = 1.0f;
    bool isStreakActive = false;
    float streakTimeRemaining = 5.0f; 
    int currentGraceCharges = 1;
    int maxGraceCapacity = 1;

    // Wave Progression & Kills Tracking
    int totalCactiKilled = 0;
    int cycleCount = 0;

    // Respawn & Mushroom Trackers
    int movesToCactusRespawn = 0;
    bool pendingCactusRespawn = false;
    int movesSinceLastCactusKill = 0;
};

#endif // TYPES_HPP