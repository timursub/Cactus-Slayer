#ifndef GAME_RULES_HPP
#define GAME_RULES_HPP

#include "Types.hpp"
#include <vector>

//all game rules


const int   MAX_DASH_CHARGES       = 3;
const int   MAX_KNIVES_PER_CELL    = 2;
const int   KILLS_TO_START_STREAK  = 3;
const float MAX_STREAK_TIME        = 4.0f;
const int   EMPTY_MOVES_TO_FALL    = 3;
const int   MUSHROOM_MIN_SCORE     = 15000;

// What happened during a rules call, in order, so main.cpp can play animations and sounds for it.
enum GameEventType {
    EVENT_CACTUS_KILLED,    // pos, dir (knife direction, {0,0} if not a knife), knivesOnCell
    EVENT_CACTUS_SPAWNED,   // pos, knivesOnCell
    EVENT_MUSHROOM_SPAWNED, // pos, mushroom, knivesOnCell
    EVENT_MUSHROOM_HIT,     // pos, mushroom, dir, knivesOnCell (a knife hit it, it survives)
    EVENT_KNIFE_LANDED,     // pos, dir, knivesOnCell (knife hit nothing)
    EVENT_HERO_ATTACKED,    // dir
    EVENT_HERO_FELL,        // too many empty moves in a row
    EVENT_HERO_HURT,        // ended the move next to a cactus. flinch: alive and not mid-attack
    EVENT_MUSHROOM_PICKED,  // pos, mushroom
    EVENT_STREAK_STARTED,
    EVENT_FLOWERS_HEALED    // 3 flowers became 1 HP
};

struct GameEvent {
    GameEventType type;
    Position pos = {0, 0};
    Position dir = {0, 0};
    int knivesOnCell = 0;   // knives already lying there before the event
    MushroomType mushroom = MSH_HP;
    bool flinch = false;
};

using GameEvents = std::vector<GameEvent>;

// --- Questions ---
bool IsOnBoard(Position pos);
bool IsShieldActive(const GameContext& ctx, double now);
bool CanDash(const GameContext& ctx, double now);
bool CanThrowKnife(const GameContext& ctx, Position dir);
int  CountDroppedKnivesAt(Position pos);

// Where one directional key press takes the hero. Returns false if a wall blocks it.
// target must start as ctx.hero. isDash is set when the press is a wall-to-wall dash.
bool AimMove(const GameContext& ctx, Position dir, bool wantsDash, double now, Position& target, bool& isDash);

// Actions 
void StartGame(GameContext& ctx, const PlayerUpgrades& upgrades);
void UpdateStreakTimer(GameContext& ctx, float dt);
void ThrowKnife(GameContext& ctx, Position dir, double now, GameEvents& events);
void DashHero(GameContext& ctx, const PlayerUpgrades& upgrades, Position target, double now, GameEvents& events);
void MoveHero(GameContext& ctx, const PlayerUpgrades& upgrades, Position target, double now, GameEvents& events);

// Call after any action
void FinishTurn(GameContext& ctx, bool heroMoved, GameEvents& events);

//  Upgrade values by level 
// Highest purchasable levels (last index of each table in GameRules.cpp)
constexpr int MAX_STANDARD_LVL  = 5; // Max HP, shield duration, mushroom spawn rate
constexpr int MAX_MUSH_HP_LVL   = 2;
constexpr int MAX_MUSH_KILL_LVL = 2;

float GetShieldDuration(int lvl);
int   GetMaxPlayerHp(int lvl);
int   GetMushroomHpBonus(int lvl);
int   GetMushroomCactusKills(int lvl);
float GetMushroomSpawnChance(int lvl);

#endif // GAME_RULES_HPP
