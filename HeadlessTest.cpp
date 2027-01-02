// Tests for the real game rules (GameRules.cpp). No window, no raylib.
//   make test       checks every rule, fails the build if one is wrong
//   make simulate   plays thousands of bot games and prints balance numbers
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <string>
#include <vector>
#include "GameRules.hpp"
#include "SwipeGesture.hpp"
#include "Cactus.hpp"
#include "Mushroom.hpp"
#include "Knife.hpp"

// ---------------------------------------------------------------- Tiny test kit

static int checks = 0;
static int failures = 0;

#define CHECK(cond) Check((cond), #cond, __LINE__)
#define CHECK_EQ(actual, expected) CheckEq((actual), (expected), #actual, __LINE__)

static void Check(bool ok, const char* what, int line) {
    checks++;
    if (ok) return;
    failures++;
    std::cout << "FAIL HeadlessTest.cpp:" << line << "  " << what << "\n";
}

template <typename A, typename B>
static void CheckEq(A actual, B expected, const char* what, int line) {
    checks++;
    if (actual == expected) return;
    failures++;
    std::cout << "FAIL HeadlessTest.cpp:" << line << "  " << what << " is " << actual << ", expected " << expected << "\n";
}

static bool Near(float a, float b) { return std::fabs(a - b) < 0.001f; }

static int CountEvents(const GameEvents& events, GameEventType type) {
    return (int)std::count_if(events.begin(), events.end(), [&](const GameEvent& e) { return e.type == type; });
}

// A fresh run on an empty board. Each test places exactly what it needs.
struct Game {
    GameContext ctx;
    PlayerUpgrades upgrades;
    GameEvents events;
    double now = 100.0;

    explicit Game(Position hero = {1, 1}, PlayerUpgrades up = {}) : upgrades(up) {
        StartGame(ctx, upgrades);
        cactuses.clear();
        ctx.hero = hero;
    }
    void Move(Position target)  { events.clear(); MoveHero(ctx, upgrades, target, now, events); }
    void Dash(Position target)  { events.clear(); DashHero(ctx, upgrades, target, now, events); }
    void Throw(Position dir)    { events.clear(); ThrowKnife(ctx, dir, now, events); }
    void Finish(bool moved)     { events.clear(); FinishTurn(ctx, moved, events); }
    void Shield()               { ctx.shieldEndTime = (float)now + 1.0f; }
    void Streak(int kills)      { ctx.streakKills = kills; ctx.isStreakActive = true;
                                  ctx.streakTimeRemaining = 2.0f; ctx.streakMultiplier = 2.1f; }
};

// ---------------------------------------------------------------- Tests

static void TestStart() {
    PlayerUpgrades up;
    up.playerHpLvl = 2;
    up.knifeLvl = 1;
    GameContext ctx;
    ctx.score = 999;
    ctx.totalCactiKilled = 50;
    mushrooms.push_back({ {0, 0}, MSH_HP });
    droppedKnives.push_back({ {0, 0} });
    StartGame(ctx, up);

    CHECK(ctx.hero == (Position{1, 1}));
    CHECK_EQ(ctx.hp, 5);
    CHECK_EQ(ctx.availableKnives, 2);
    CHECK_EQ(ctx.dashCharges, 3);
    CHECK_EQ(ctx.score, 0);
    CHECK_EQ(ctx.totalCactiKilled, 0);
    CHECK_EQ(cactuses.size(), 1u);
    CHECK(mushrooms.empty() && droppedKnives.empty());
    CHECK(!IsNearToCactus(ctx.hero));
}

static void TestAiming() {
    Game g({0, 1});
    Position target = g.ctx.hero;
    bool dash = false;

    CHECK(!AimMove(g.ctx, {-1, 0}, false, g.now, target, dash)); // wall
    CHECK(target == g.ctx.hero);

    CHECK(AimMove(g.ctx, {1, 0}, false, g.now, target, dash));
    CHECK(target == (Position{1, 1}) && !dash);

    target = g.ctx.hero;
    CHECK(AimMove(g.ctx, {1, 0}, true, g.now, target, dash));
    CHECK(target == (Position{2, 1}) && dash);

    // From the middle there is no room to dash, so it is a normal step
    target = g.ctx.hero; dash = false;
    CHECK(AimMove(g.ctx, {0, 1}, true, g.now, target, dash));
    CHECK(target == (Position{0, 2}) && !dash);

    // No charges, or a shield, also turn a dash into a step
    g.ctx.dashCharges = 0;
    target = g.ctx.hero;
    CHECK(AimMove(g.ctx, {1, 0}, true, g.now, target, dash) && !dash);
    g.ctx.dashCharges = 3;
    g.Shield();
    target = g.ctx.hero;
    CHECK(AimMove(g.ctx, {1, 0}, true, g.now, target, dash) && !dash);
}

static void TestMove() {
    Game g;
    g.ctx.dashCharges = 1;
    g.Move({2, 1});
    CHECK(g.ctx.hero == (Position{2, 1}));
    CHECK_EQ(g.ctx.dashCharges, 2);
    CHECK_EQ(g.ctx.score, 0);
    CHECK_EQ(g.ctx.consecutiveEmptyMoves, 1);

    g.ctx.dashCharges = 3;
    g.Move({1, 1});
    CHECK_EQ(g.ctx.dashCharges, 3); // capped
}

static void TestAttackByMoving() {
    Game g;
    cactuses = { {2, 1} };
    g.Move({2, 1});
    CHECK(cactuses.empty());
    CHECK(g.ctx.hero == (Position{2, 1}));
    CHECK_EQ(g.ctx.score, 250);
    CHECK_EQ(g.ctx.flowers, 1);
    CHECK_EQ(g.ctx.streakKills, 1);
    CHECK_EQ(g.ctx.totalCactiKilled, 1);
    CHECK_EQ(g.ctx.hp, 3);
    CHECK_EQ(CountEvents(g.events, EVENT_CACTUS_KILLED), 1);
    CHECK_EQ(CountEvents(g.events, EVENT_HERO_ATTACKED), 1);
}

static void TestProximityDamage() {
    Game g({0, 0});
    cactuses = { {2, 0} };
    g.Move({1, 0});
    CHECK_EQ(g.ctx.hp, 2);
    CHECK_EQ(CountEvents(g.events, EVENT_HERO_HURT), 1);

    Game diagonal({0, 1});
    cactuses = { {2, 2} };
    diagonal.Move({1, 1});
    CHECK_EQ(diagonal.ctx.hp, 3); // diagonal is safe

    Game shielded({0, 0});
    cactuses = { {2, 0} };
    shielded.Shield();
    shielded.Move({1, 0});
    CHECK_EQ(shielded.ctx.hp, 3);
}

static void TestThreeEmptyMovesHurt() {
    Game g;
    g.Move({0, 1});
    g.Move({1, 1});
    CHECK_EQ(g.ctx.hp, 3);
    g.Move({0, 1});
    CHECK_EQ(g.ctx.hp, 2);
    CHECK_EQ(g.ctx.consecutiveEmptyMoves, 0);
    CHECK_EQ(CountEvents(g.events, EVENT_HERO_FELL), 1);

    // A kill in between starts the count again
    Game k;
    k.Move({0, 1});
    k.Move({1, 1});
    cactuses = { {0, 1} };
    k.Move({0, 1});
    CHECK_EQ(k.ctx.hp, 3);
    CHECK_EQ(k.ctx.consecutiveEmptyMoves, 0);

    // The shield blocks the damage
    Game s;
    s.Shield();
    s.Move({0, 1});
    s.Move({1, 1});
    s.Move({0, 1});
    CHECK_EQ(s.ctx.hp, 3);
}

static void TestDash() {
    Game g({0, 1});
    cactuses = { {1, 1}, {2, 1}, {0, 0} };
    g.Dash({2, 1});
    CHECK(g.ctx.hero == (Position{2, 1}));
    CHECK_EQ(g.ctx.dashCharges, 2);
    CHECK_EQ(cactuses.size(), 1u); // the one off the line survives
    CHECK(IsCactusAt({0, 0}));
    CHECK_EQ(g.ctx.score, 500);
    CHECK_EQ(g.ctx.flowers, 2);
    CHECK_EQ(g.ctx.totalCactiKilled, 2);

    Game empty({0, 1});
    empty.Dash({2, 1});
    CHECK_EQ(empty.ctx.score, 0);
    CHECK_EQ(empty.ctx.consecutiveEmptyMoves, 1);

    CHECK(CanDash(empty.ctx, empty.now));
    empty.Shield();
    CHECK(!CanDash(empty.ctx, empty.now));
}

static void TestKnifeHitsCactus() {
    Game g({0, 0});
    cactuses = { {2, 2} };
    g.Throw({1, 1});
    CHECK(cactuses.empty());
    CHECK_EQ(g.ctx.availableKnives, 0);
    CHECK_EQ(g.ctx.score, 250);
    CHECK_EQ(g.ctx.flowers, 1);
    CHECK_EQ(CountDroppedKnivesAt({2, 2}), 1);
    CHECK(g.ctx.hero == (Position{0, 0}));

    g.Throw({1, 1}); // no knife left: nothing happens
    CHECK_EQ(g.ctx.availableKnives, 0);
    CHECK(g.events.empty());
}

static void TestKnifeStopsAtFirstCactus() {
    Game g({0, 0});
    cactuses = { {1, 1}, {2, 2} };
    g.Throw({1, 1});
    CHECK(!IsCactusAt({1, 1}));
    CHECK(IsCactusAt({2, 2}));
}

static void TestKnifeMissAndPickup() {
    Game g({0, 0});
    g.Throw({1, 1});
    CHECK_EQ(CountDroppedKnivesAt({2, 2}), 1); // flies to the far corner
    CHECK_EQ(g.ctx.consecutiveEmptyMoves, 1);
    CHECK_EQ(CountEvents(g.events, EVENT_KNIFE_LANDED), 1);

    g.ctx.hero = {1, 2};
    g.Move({2, 2});
    CHECK_EQ(g.ctx.availableKnives, 1);
    CHECK(droppedKnives.empty());

    CHECK(!CanThrowKnife(g.ctx, {1, 1})); // off the board
    g.Throw({1, 1});
    CHECK_EQ(g.ctx.availableKnives, 1);
}

static void TestKnifeDoesNotKillMushroom() {
    Game g({0, 0});
    mushrooms.push_back({ {1, 1}, MSH_HP });
    g.Throw({1, 1});
    CHECK_EQ(mushrooms.size(), 1u);
    CHECK_EQ(CountDroppedKnivesAt({1, 1}), 1);
    CHECK_EQ(CountEvents(g.events, EVENT_MUSHROOM_HIT), 1);
    CHECK_EQ(g.ctx.hp, 3);
}

static void TestStreak() {
    Game g({0, 0});
    cactuses = { {1, 0} };
    g.Move({1, 0});
    cactuses = { {2, 0} };
    g.Move({2, 0});
    CHECK(!g.ctx.isStreakActive);
    CHECK_EQ(g.ctx.score, 500);

    cactuses = { {2, 1} };
    g.Move({2, 1}); // third kill starts it
    CHECK_EQ(CountEvents(g.events, EVENT_STREAK_STARTED), 1);
    CHECK(g.ctx.isStreakActive);
    CHECK(Near(g.ctx.streakMultiplier, 2.1f));
    CHECK(Near(g.ctx.streakTimeRemaining, 4.0f));
    CHECK_EQ(g.ctx.score, 500 + 525);

    UpdateStreakTimer(g.ctx, 2.5f);
    cactuses = { {2, 2} };
    g.Move({2, 2}); // fourth kill adds a second and 0.1x
    CHECK(Near(g.ctx.streakTimeRemaining, 2.5f));
    CHECK(Near(g.ctx.streakMultiplier, 2.2f));

    cactuses = { {1, 2} };
    UpdateStreakTimer(g.ctx, 0.1f);
    g.Move({1, 2});
    cactuses = { {0, 2} };
    g.Move({0, 2});
    CHECK(Near(g.ctx.streakTimeRemaining, 4.0f)); // never above 4 seconds

    UpdateStreakTimer(g.ctx, 4.0f);
    CHECK(!g.ctx.isStreakActive);
    CHECK_EQ(g.ctx.streakKills, 0);
    CHECK(Near(g.ctx.streakMultiplier, 1.0f));
}

static void TestGrace() {
    Game g;
    g.Streak(3);
    g.Move({0, 1}); // one empty move is forgiven
    CHECK(g.ctx.isStreakActive);
    CHECK_EQ(g.ctx.currentGraceCharges, 0);
    g.Move({1, 1}); // the second ends the streak
    CHECK(!g.ctx.isStreakActive);
    CHECK_EQ(g.ctx.streakKills, 0);
    CHECK_EQ(g.ctx.currentGraceCharges, 1);

    Game refill;
    refill.Streak(3);
    refill.Move({0, 1});
    cactuses = { {1, 1} };
    refill.Move({1, 1}); // a kill gives the grace step back
    CHECK_EQ(refill.ctx.currentGraceCharges, 1);

    Game shielded;
    shielded.Streak(3);
    shielded.Shield();
    shielded.Move({0, 1});
    shielded.Move({1, 1});
    CHECK(shielded.ctx.isStreakActive);
    CHECK_EQ(shielded.ctx.currentGraceCharges, 1);

    Game buildup; // no streak yet: an empty move resets the count
    buildup.ctx.streakKills = 2;
    buildup.Move({0, 1});
    CHECK_EQ(buildup.ctx.streakKills, 0);
}

static void TestHpAndShieldMushrooms() {
    PlayerUpgrades up;
    up.hpMushroomLvl = 2;
    up.shieldLvl = 1;

    Game hp({1, 1}, up);
    mushrooms.push_back({ {0, 1}, MSH_HP });
    hp.ctx.consecutiveEmptyMoves = 2;
    hp.Move({0, 1});
    CHECK_EQ(hp.ctx.hp, 6); // 3 + 3, and the mushroom is not an empty move
    CHECK_EQ(hp.ctx.consecutiveEmptyMoves, 0);
    CHECK(mushrooms.empty());
    CHECK_EQ(CountEvents(hp.events, EVENT_MUSHROOM_PICKED), 1);

    Game shield({1, 1}, up);
    mushrooms.push_back({ {0, 1}, MSH_SHIELD });
    cactuses = { {0, 0} };
    shield.Move({0, 1});
    CHECK_EQ(shield.ctx.hp, 3); // protected on the same move
    CHECK(IsShieldActive(shield.ctx, shield.now + 2.4));
    CHECK(!IsShieldActive(shield.ctx, shield.now + 2.6));
}

static void TestKillMushroom() {
    PlayerUpgrades up;
    up.killMushroomLvl = 1; // kills 2

    Game g({1, 1}, up);
    g.ctx.totalCactiKilled = 50; // three-cactus stage
    cactuses = { {2, 0}, {2, 2}, {2, 1} };
    mushrooms.push_back({ {0, 1}, MSH_KILL_CACTUS });
    g.Move({0, 1});
    CHECK_EQ(cactuses.size(), 1u);
    CHECK_EQ(g.ctx.score, 500);
    CHECK_EQ(g.ctx.flowers, 2);
    CHECK(g.ctx.pendingCactusRespawn);

    // The refill waits: this turn still counts as the first of two moves
    g.Finish(true);
    CHECK_EQ(g.ctx.movesToCactusRespawn, 1);
    CHECK_EQ(cactuses.size(), 2u); // target 3, minus the one held back
    g.Finish(false);
    CHECK_EQ(g.ctx.movesToCactusRespawn, 1); // standing still doesn't count
    g.Finish(true);
    CHECK(!g.ctx.pendingCactusRespawn);
    CHECK_EQ(cactuses.size(), 3u);

    // One-cactus stage: a new one appears at once
    Game first;
    cactuses = { {2, 2} };
    mushrooms.push_back({ {0, 1}, MSH_KILL_CACTUS });
    first.Move({0, 1});
    CHECK_EQ(cactuses.size(), 1u);
    CHECK(!first.ctx.pendingCactusRespawn);
    CHECK_EQ(CountEvents(first.events, EVENT_CACTUS_SPAWNED), 1);
}

static void TestKillMushroomStreakBonus() {
    // Same bonus whether the hero walks or dashes onto it
    PlayerUpgrades up;
    up.killMushroomLvl = 2; // kills 3
    const std::vector<Position> three = { {2, 0}, {1, 0}, {2, 2} };

    Game walk({1, 1}, up);
    cactuses = three;
    mushrooms.push_back({ {0, 1}, MSH_KILL_CACTUS });
    walk.Move({0, 1});
    CHECK(Near(walk.ctx.streakMultiplier, 2.1f));

    Game dash({2, 1}, up);
    cactuses = three;
    mushrooms.push_back({ {0, 1}, MSH_KILL_CACTUS });
    dash.Dash({0, 1});
    CHECK(Near(dash.ctx.streakMultiplier, 2.1f));
}

static void TestMushroomSpawning() {
    auto spawns = [](int score, int movesSinceKill) {
        int count = 0;
        for (int i = 0; i < 2000; i++) {
            Game g;
            g.ctx.score = score;
            g.ctx.movesSinceLastCactusKill = movesSinceKill;
            g.upgrades.mushSpawnRateLvl = 5;
            g.Move({0, 1});
            count += (int)mushrooms.size();
        }
        return count;
    };
    CHECK_EQ(spawns(14999, 0), 0);
    CHECK_EQ(spawns(15000, 2), 0); // too long since the last kill
    int seen = spawns(15000, 0);   // 5% of 2000 is about 100
    CHECK(seen > 50 && seen < 160);
}

static void TestFlowersAndRefill() {
    Game g;
    g.ctx.flowers = 4;
    g.ctx.hp = 0;
    g.Finish(false);
    CHECK_EQ(g.ctx.hp, 1); // flowers heal before the death check
    CHECK_EQ(g.ctx.flowers, 1);
    CHECK_EQ(g.ctx.score, 200);
    CHECK_EQ(cactuses.size(), 1u);

    Game dead;
    dead.ctx.hp = -1;
    dead.Finish(false);
    CHECK_EQ(dead.ctx.hp, 0);
}

static void TestWaves() {
    int cycle = 0;
    CHECK_EQ(GetCactusAmount(0, cycle), 1);
    CHECK_EQ(GetCactusAmount(19, cycle), 1);
    CHECK_EQ(GetCactusAmount(20, cycle), 2);
    CHECK_EQ(GetCactusAmount(45, cycle), 3);
    CHECK_EQ(GetCactusAmount(78, cycle), 2);
    CHECK_EQ(cycle, 0);
    CHECK_EQ(GetCactusAmount(103, cycle), 1);
    CHECK_EQ(cycle, 1);
}

static void TestUpgradeValues() {
    CHECK_EQ(GetMaxPlayerHp(0), 3);
    CHECK_EQ(GetMaxPlayerHp(5), 8);
    CHECK_EQ(GetMaxPlayerHp(99), 8);
    CHECK(Near(GetShieldDuration(0), 2.0f));
    CHECK(Near(GetShieldDuration(5), 5.0f));
    CHECK_EQ(GetMushroomHpBonus(2), 3);
    CHECK_EQ(GetMushroomCactusKills(0), 1);
    CHECK_EQ(GetMushroomCactusKills(2), 3);
}

static void TestSwipeDirections() {
    auto is = [](float dx, float dy, Position want) { return GetSwipeDir(dx, dy) == want; };
    CHECK(is(0, 0, {0, 0}));
    CHECK(is(20, 20, {0, 0}));   // 28 px, under the minimum
    CHECK(is(31, 0, {1, 0}));
    CHECK(is(0, -60, {0, -1}));
    CHECK(is(100, 45, {1, 0}));  // 24 degrees: straight
    CHECK(is(100, 49, {1, 1}));  // 26 degrees: diagonal
    CHECK(is(-45, 100, {0, 1}));
    CHECK(is(-60, -60, {-1, -1}));
}

static void TestSwipeGesture() {
    const float dt = 1.0f / 60.0f;
    SwipeGesture s;
    Position dir = {0, 0};
    // Rests the pointer and counts how many holds fire
    auto rest = [&](float x, float y, int frames) {
        int held = 0;
        for (int i = 0; i < frames; i++) held += s.Update(x, y, true, dt, dir) == SWIPE_HELD;
        return held;
    };

    s.Begin(100, 100); // quick swipe
    CHECK_EQ(s.Update(160, 100, true, dt, dir), SWIPE_NONE);
    CHECK_EQ(s.Update(170, 105, false, dt, dir), SWIPE_RELEASED);
    CHECK((dir == Position{1, 0}));
    CHECK_EQ(s.Update(170, 105, false, dt, dir), SWIPE_NONE);

    s.Begin(100, 100); // hold fires once, then the release does nothing
    CHECK_EQ(rest(100, 160, 60), 1);
    CHECK_EQ(s.Update(100, 160, false, dt, dir), SWIPE_NONE);

    s.Begin(100, 100); // pressing without moving never dashes, and can still become a swipe
    CHECK_EQ(rest(102, 101, 60), 0);
    CHECK_EQ(s.Update(40, 100, false, dt, dir), SWIPE_RELEASED);
    CHECK((dir == Position{-1, 0}));

    s.Begin(100, 100); // a slow swipe that keeps moving is not a hold
    int held = 0;
    for (int i = 0; i < 60; i++) held += s.Update(100 + i * 3.0f, 100, true, dt, dir) == SWIPE_HELD;
    CHECK_EQ(held, 0);
    CHECK_EQ(s.Update(280, 100, false, dt, dir), SWIPE_RELEASED);

    s.Begin(100, 100); // a held diagonal waits for the release
    CHECK_EQ(rest(150, 50, 60), 0);
    CHECK_EQ(s.Update(150, 50, false, dt, dir), SWIPE_RELEASED);
    CHECK((dir == Position{1, -1}));

    s.Begin(100, 100); // dragging back to the start takes the swipe back
    s.Update(160, 100, true, dt, dir);
    CHECK_EQ(s.Update(105, 100, false, dt, dir), SWIPE_NONE);

    s.Begin(100, 100);
    s.Cancel();
    CHECK_EQ(s.Update(160, 100, false, dt, dir), SWIPE_NONE);
}

// ---------------------------------------------------------------- Bot

// Picks one action and plays it through the real rules.
static void PlayBotTurn(Game& g, bool aggressive) {
    const Position diagonals[4] = { {-1, -1}, {1, -1}, {-1, 1}, {1, 1} };
    const Position sides[4] = { {0, -1}, {0, 1}, {-1, 0}, {1, 0} };
    GameContext& ctx = g.ctx;
    bool canFight = aggressive || IsShieldActive(ctx, g.now);

    // 1. Throw at a diagonal cactus
    for (Position d : diagonals) {
        if (CanThrowKnife(ctx, d) && IsCactusAt({ ctx.hero.x + d.x, ctx.hero.y + d.y })) {
            g.Throw(d);
            return g.Finish(false);
        }
    }

    std::vector<Position> steps;
    for (Position d : sides) {
        Position p = { ctx.hero.x + d.x, ctx.hero.y + d.y };
        if (IsOnBoard(p)) steps.push_back(p);
    }

    auto step = [&](Position p) { g.Move(p); g.Finish(true); };
    auto stepToAny = [&](auto isGood) {
        std::vector<Position> good;
        for (Position p : steps) if (isGood(p)) good.push_back(p);
        if (good.empty()) return false;
        step(good[rand() % good.size()]);
        return true;
    };

    // 2. Pick a knife back up
    for (Position p : steps) {
        if (CountDroppedKnivesAt(p) > 0 && !IsCactusAt(p)) return step(p);
    }
    // 3. Dash through a cactus
    for (Position d : sides) {
        Position mid = { ctx.hero.x + d.x, ctx.hero.y + d.y };
        Position target = ctx.hero;
        bool isDash = false;
        if (canFight && AimMove(ctx, d, true, g.now, target, isDash) && isDash && (IsCactusAt(mid) || IsCactusAt(target))) {
            g.Dash(target);
            return g.Finish(true);
        }
    }
    // 4. Attack, else stay safe, else anything
    if (canFight && stepToAny([](Position p) { return IsCactusAt(p); })) return;
    if (stepToAny([](Position p) { return !IsCactusAt(p) && !IsNearToCactus(p); })) return;
    if (stepToAny([](Position p) { return !IsCactusAt(p); })) return;
    stepToAny([](Position) { return true; });
}

static PlayerUpgrades MaxUpgrades() {
    PlayerUpgrades up;
    up.shieldLvl = 5;
    up.hpMushroomLvl = 2;
    up.killMushroomLvl = 2;
    up.mushSpawnRateLvl = 5;
    up.playerHpLvl = 5;
    up.knifeLvl = 1;
    return up;
}

static const int    MAX_BOT_TURNS = 2000;
static const double BOT_TURN_TIME = 0.4; // seconds between bot actions

// Whole games must never leave the board in an impossible state
static void TestBotGamesStayValid() {
    bool valid = true;
    int finished = 0;
    for (int i = 0; i < 400; i++) {
        Game g({1, 1}, i % 2 ? MaxUpgrades() : PlayerUpgrades{});
        g.ctx.score = (i % 4 < 2) ? 0 : MUSHROOM_MIN_SCORE; // half the games have mushrooms from the start
        g.Finish(false);
        for (int turn = 0; turn < MAX_BOT_TURNS && g.ctx.hp > 0; turn++) {
            UpdateStreakTimer(g.ctx, (float)BOT_TURN_TIME);
            PlayBotTurn(g, i % 8 < 4);
            g.now += BOT_TURN_TIME;

            const GameContext& c = g.ctx;
            valid = valid && IsOnBoard(c.hero) && !IsCactusAt(c.hero);
            valid = valid && c.availableKnives + (int)droppedKnives.size() == c.maxKnives;
            valid = valid && c.dashCharges >= 0 && c.dashCharges <= MAX_DASH_CHARGES;
            valid = valid && c.currentGraceCharges >= 0 && c.currentGraceCharges <= c.maxGraceCapacity;
            valid = valid && c.streakTimeRemaining >= 0.0f && c.streakTimeRemaining <= MAX_STREAK_TIME;
            valid = valid && c.flowers < 3 && c.hp >= 0 && mushrooms.size() <= 1 && cactuses.size() <= 3;
        }
        if (g.ctx.hp == 0) finished++;
    }
    CHECK(valid);
    CHECK(finished > 0);
}

static void Simulate(int runs, bool aggressive) {
    long long totalScore = 0, totalTurns = 0;
    int best = 0;
    for (int i = 0; i < runs; i++) {
        Game g({1, 1}, MaxUpgrades());
        g.Finish(false);
        int turn = 0;
        for (; turn < MAX_BOT_TURNS && g.ctx.hp > 0; turn++) {
            UpdateStreakTimer(g.ctx, (float)BOT_TURN_TIME);
            PlayBotTurn(g, aggressive);
            g.now += BOT_TURN_TIME;
        }
        totalScore += g.ctx.score;
        totalTurns += turn;
        best = std::max(best, g.ctx.score);
    }
    std::cout << (aggressive ? "Aggressive bot" : "Passive bot") << " (" << runs << " games, all upgrades)\n"
              << "  average score " << totalScore / runs << ", best " << best
              << ", average turns " << totalTurns / runs << "\n";
}

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "simulate") {
        srand((unsigned)time(NULL));
        Simulate(2000, false);
        Simulate(2000, true);
        return 0;
    }

    srand(1); // same numbers every time, so a failure can be repeated
    TestStart();
    TestAiming();
    TestMove();
    TestAttackByMoving();
    TestProximityDamage();
    TestThreeEmptyMovesHurt();
    TestDash();
    TestKnifeHitsCactus();
    TestKnifeStopsAtFirstCactus();
    TestKnifeMissAndPickup();
    TestKnifeDoesNotKillMushroom();
    TestStreak();
    TestGrace();
    TestHpAndShieldMushrooms();
    TestKillMushroom();
    TestKillMushroomStreakBonus();
    TestMushroomSpawning();
    TestFlowersAndRefill();
    TestWaves();
    TestUpgradeValues();
    TestSwipeDirections();
    TestSwipeGesture();
    TestBotGamesStayValid();

    std::cout << checks - failures << " of " << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
