#include "GameRules.hpp"
#include "Cactus.hpp"
#include "Mushroom.hpp"
#include "Knife.hpp"
#include <algorithm>
#include <cstdlib>

// ---------------------------------------------------------------- Questions

bool IsOnBoard(Position pos) {
    return pos.x >= 0 && pos.x <= 2 && pos.y >= 0 && pos.y <= 2;
}

bool IsShieldActive(const GameContext& ctx, double now) {
    return now < ctx.shieldEndTime;
}

bool CanDash(const GameContext& ctx, double now) {
    return ctx.dashCharges > 0 && !IsShieldActive(ctx, now);
}

bool CanThrowKnife(const GameContext& ctx, Position dir) {
    return ctx.availableKnives > 0 && IsOnBoard({ ctx.hero.x + dir.x, ctx.hero.y + dir.y });
}

int CountDroppedKnivesAt(Position pos) {
    int count = 0;
    for (const auto& k : droppedKnives) {
        if (k.pos == pos) count++;
    }
    return count;
}

static const Mushroom* FindMushroomAt(Position pos) {
    for (const auto& m : mushrooms) {
        if (m.pos == pos) return &m;
    }
    return nullptr;
}

bool AimMove(const GameContext& ctx, Position dir, bool wantsDash, double now, Position& target, bool& isDash) {
    Position twoAway = { ctx.hero.x + 2 * dir.x, ctx.hero.y + 2 * dir.y };
    Position oneAway = { ctx.hero.x + dir.x, ctx.hero.y + dir.y };

    if (wantsDash && CanDash(ctx, now) && IsOnBoard(twoAway)) {
        if (dir.x != 0) target.x = twoAway.x;
        if (dir.y != 0) target.y = twoAway.y;
        isDash = true;
        return true;
    }
    if (IsOnBoard(oneAway)) {
        target.x += dir.x;
        target.y += dir.y;
        return true;
    }
    return false;
}

// Score, flowers and streak for killing one or more cactuses at once.
static void RewardKills(GameContext& ctx, int kills, GameEvents& events) {
    ctx.consecutiveEmptyMoves = 0;
    ctx.movesSinceLastCactusKill = 0;
    ctx.streakKills += kills;
    if (ctx.currentGraceCharges < ctx.maxGraceCapacity) ctx.currentGraceCharges++;

    if (ctx.streakKills >= KILLS_TO_START_STREAK) {
        if (!ctx.isStreakActive) {
            ctx.isStreakActive = true;
            ctx.streakTimeRemaining = MAX_STREAK_TIME;
            events.push_back({ EVENT_STREAK_STARTED, ctx.hero });
        } else {
            ctx.streakTimeRemaining = std::min(ctx.streakTimeRemaining + 1.0f, MAX_STREAK_TIME);
        }
        ctx.streakMultiplier = 2.1f + (float)(ctx.streakKills - KILLS_TO_START_STREAK) * 0.1f;
    }

    ctx.score += (int)(250 * kills * ctx.streakMultiplier);
    ctx.flowers += kills;
}

// A move that killed nothing and found no mushroom. The shield blocks every penalty.
static void PunishEmptyMove(GameContext& ctx, double now, GameEvents& events) {
    bool shielded = IsShieldActive(ctx, now);

    ctx.consecutiveEmptyMoves++;
    if (ctx.consecutiveEmptyMoves >= EMPTY_MOVES_TO_FALL) {
        if (!shielded) ctx.hp--;
        ctx.consecutiveEmptyMoves = 0;
        events.push_back({ EVENT_HERO_FELL, ctx.hero });
    }

    if (shielded) return;

    if (!ctx.isStreakActive) {
        ctx.streakKills = 0;
        return;
    }
    ctx.currentGraceCharges--;
    if (ctx.currentGraceCharges < 0) {
        ctx.isStreakActive = false;
        ctx.streakKills = 0;
        ctx.streakMultiplier = 1.0f;
        ctx.currentGraceCharges = ctx.maxGraceCapacity;
    }
}

static void DropKnifeAt(Position pos) {
    if (CountDroppedKnivesAt(pos) < MAX_KNIVES_PER_CELL) droppedKnives.push_back({ pos });
}

static void KillCactusAt(Position pos, Position knifeDir, GameEvents& events) {
    events.push_back({ EVENT_CACTUS_KILLED, pos, knifeDir, CountDroppedKnivesAt(pos) });
    cactuses.erase(std::remove(cactuses.begin(), cactuses.end(), pos), cactuses.end());
}

static void SpawnCactusWithEvent(const GameContext& ctx, GameEvents& events) {
    SpawnCactus(ctx.hero);
    Position pos = cactuses.back();
    events.push_back({ EVENT_CACTUS_SPAWNED, pos, {0, 0}, CountDroppedKnivesAt(pos) });
}

static void TrySpawnMushroom(const GameContext& ctx, const PlayerUpgrades& upgrades, GameEvents& events) {
    if (ctx.score < MUSHROOM_MIN_SCORE || !mushrooms.empty()) return;

    float chance = GetMushroomSpawnChance(upgrades.mushSpawnRateLvl);
    if ((rand() % 1000) >= chance * 10.0f) return; // tenths of a percent

    SpawnMushroom(ctx.hero);
    const Mushroom& m = mushrooms.back();
    events.push_back({ EVENT_MUSHROOM_SPAWNED, m.pos, {0, 0}, CountDroppedKnivesAt(m.pos), m.type });
}

static void CollectKnives(GameContext& ctx) {
    for (auto it = droppedKnives.begin(); it != droppedKnives.end(); ) {
        if (it->pos == ctx.hero) {
            if (ctx.availableKnives < ctx.maxKnives) ctx.availableKnives++;
            it = droppedKnives.erase(it);
        } else {
            ++it;
        }
    }
}

static void KillRandomCactuses(GameContext& ctx, const PlayerUpgrades& upgrades, GameEvents& events) {
    ctx.totalCactiKilled++; // counts as one kill for wave progress, however many die

    int kills = 0;
    int maxKills = GetMushroomCactusKills(upgrades.killMushroomLvl);
    while (kills < maxKills && !cactuses.empty()) {
        KillCactusAt(cactuses[rand() % cactuses.size()], {0, 0}, events);
        kills++;
    }
    if (kills > 0) RewardKills(ctx, kills, events);

    // One-cactus stages respawn at once, bigger stages wait for the countdown
    int cycle = 0;
    if (cactuses.empty() && GetCactusAmount(ctx.totalCactiKilled, cycle) == 1) {
        SpawnCactusWithEvent(ctx, events);
        ctx.pendingCactusRespawn = false;
        ctx.movesToCactusRespawn = 0;
    } else {
        ctx.pendingCactusRespawn = true;
        ctx.movesToCactusRespawn = 2;
    }
}

static void PickUpMushroom(GameContext& ctx, const PlayerUpgrades& upgrades, double now, GameEvents& events) {
    for (auto it = mushrooms.begin(); it != mushrooms.end(); ) {
        if (!(it->pos == ctx.hero)) {
            ++it;
            continue;
        }
        events.push_back({ EVENT_MUSHROOM_PICKED, it->pos, {0, 0}, 0, it->type });
        switch (it->type) {
            case MSH_HP:          ctx.hp += GetMushroomHpBonus(upgrades.hpMushroomLvl); break;
            case MSH_SHIELD:      ctx.shieldEndTime = (float)now + GetShieldDuration(upgrades.shieldLvl); break;
            case MSH_KILL_CACTUS: KillRandomCactuses(ctx, upgrades, events); break;
        }
        it = mushrooms.erase(it);
    }
}

static void TakeProximityDamage(GameContext& ctx, bool killedSomething, double now, GameEvents& events) {
    if (!IsNearToCactus(ctx.hero) || IsShieldActive(ctx, now)) return;
    ctx.hp--;

    GameEvent hurt = { EVENT_HERO_HURT, ctx.hero };
    hurt.flinch = (ctx.hp > 0 && !killedSomething);
    events.push_back(hurt);
}

// ---------------------------------------------------------------- Actions

void StartGame(GameContext& ctx, const PlayerUpgrades& upgrades) {
    ctx = GameContext{};
    ctx.hp = GetMaxPlayerHp(upgrades.playerHpLvl);
    ctx.dashCharges = MAX_DASH_CHARGES;
    ctx.maxKnives = (upgrades.knifeLvl > 0) ? 2 : 1;
    ctx.availableKnives = ctx.maxKnives;
    ctx.streakTimeRemaining = 0.0f;

    cactuses.clear();
    mushrooms.clear();
    droppedKnives.clear();

    // Random look for each of the 9 cells
    for (auto& row : ctx.cellVariants) {
        for (int& variant : row) variant = rand() % 3;
    }

    SpawnCactus(ctx.hero);
}

void UpdateStreakTimer(GameContext& ctx, float dt) {
    if (!ctx.isStreakActive) return;
    ctx.streakTimeRemaining -= dt;
    if (ctx.streakTimeRemaining <= 0.0f) {
        ctx.isStreakActive = false;
        ctx.streakKills = 0;
        ctx.streakMultiplier = 1.0f;
        ctx.streakTimeRemaining = 0.0f;
    }
}

void ThrowKnife(GameContext& ctx, Position dir, double now, GameEvents& events) {
    if (!CanThrowKnife(ctx, dir)) return;
    ctx.availableKnives--;

    // Fly until something is hit or the next cell is off the board
    Position pos = ctx.hero;
    while (IsOnBoard({ pos.x + dir.x, pos.y + dir.y })) {
        pos = { pos.x + dir.x, pos.y + dir.y };

        if (IsCactusAt(pos)) {
            KillCactusAt(pos, dir, events);
            ctx.totalCactiKilled++;
            RewardKills(ctx, 1, events);
            DropKnifeAt(pos);
            return;
        }
        if (const Mushroom* m = FindMushroomAt(pos)) {
            events.push_back({ EVENT_MUSHROOM_HIT, pos, dir, CountDroppedKnivesAt(pos), m->type });
            DropKnifeAt(pos);
            PunishEmptyMove(ctx, now, events);
            return;
        }
    }

    events.push_back({ EVENT_KNIFE_LANDED, pos, dir, CountDroppedKnivesAt(pos) });
    DropKnifeAt(pos);
    PunishEmptyMove(ctx, now, events);
}

void DashHero(GameContext& ctx, const PlayerUpgrades& upgrades, Position target, double now, GameEvents& events) {
    ctx.dashCharges--;

    // Kill everything on the line
    int startX = std::min(ctx.hero.x, target.x), endX = std::max(ctx.hero.x, target.x);
    int startY = std::min(ctx.hero.y, target.y), endY = std::max(ctx.hero.y, target.y);
    int kills = 0;
    const std::vector<Position> before = cactuses;
    for (Position c : before) {
        if (c.x >= startX && c.x <= endX && c.y >= startY && c.y <= endY) {
            KillCactusAt(c, {0, 0}, events);
            kills++;
        }
    }
    ctx.totalCactiKilled += kills;

    if (FindMushroomAt(target)) ctx.consecutiveEmptyMoves = 0;
    if (kills > 0) RewardKills(ctx, kills, events);
    else if (!FindMushroomAt(target)) PunishEmptyMove(ctx, now, events);

    ctx.hero = target;
    CollectKnives(ctx);
    PickUpMushroom(ctx, upgrades, now, events);
    TakeProximityDamage(ctx, kills > 0, now, events);
    TrySpawnMushroom(ctx, upgrades, events);
}

void MoveHero(GameContext& ctx, const PlayerUpgrades& upgrades, Position target, double now, GameEvents& events) {
    if (ctx.dashCharges < MAX_DASH_CHARGES) ctx.dashCharges++;

    bool hitCactus = IsCactusAt(target);
    bool hitMushroom = FindMushroomAt(target) != nullptr;
    if (hitMushroom) ctx.consecutiveEmptyMoves = 0;

    if (hitCactus) {
        events.push_back({ EVENT_HERO_ATTACKED, target, { target.x - ctx.hero.x, target.y - ctx.hero.y } });
        KillCactusAt(target, {0, 0}, events);
        ctx.totalCactiKilled++;
        RewardKills(ctx, 1, events);
    } else {
        ctx.movesSinceLastCactusKill += hitMushroom ? 2 : 1;
        if (!hitMushroom) PunishEmptyMove(ctx, now, events);
    }

    ctx.hero = target;
    CollectKnives(ctx);
    PickUpMushroom(ctx, upgrades, now, events);
    TakeProximityDamage(ctx, hitCactus, now, events);
    if (ctx.movesSinceLastCactusKill < 3) TrySpawnMushroom(ctx, upgrades, events);
}

void FinishTurn(GameContext& ctx, bool heroMoved, GameEvents& events) {
    if (heroMoved && ctx.pendingCactusRespawn) {
        ctx.movesToCactusRespawn--;
        if (ctx.movesToCactusRespawn <= 0) {
            SpawnCactusWithEvent(ctx, events);
            ctx.pendingCactusRespawn = false;
        }
    }

    // 3 flowers become 1 HP. This runs before the death check, so it can save the hero.
    if (ctx.flowers >= 3) {
        ctx.hp++;
        ctx.score += 200;
        ctx.flowers -= 3;
        events.push_back({ EVENT_FLOWERS_HEALED, ctx.hero });
    }

    int targetCactuses = GetCactusAmount(ctx.totalCactiKilled, ctx.cycleCount);
    if (ctx.pendingCactusRespawn) targetCactuses--;
    while ((int)cactuses.size() < targetCactuses) SpawnCactusWithEvent(ctx, events);

    if (ctx.hp < 0) ctx.hp = 0;
}

// ---------------------------------------------------------------- Upgrade values

float GetShieldDuration(int lvl) {
    const float durations[] = { 2.0f, 2.5f, 3.0f, 3.5f, 4.5f, 5.0f };
    return durations[std::min(lvl, 5)];
}

int GetMaxPlayerHp(int lvl) {
    const int hpValues[] = { 3, 4, 5, 6, 7, 8 };
    return hpValues[std::min(lvl, 5)];
}

int GetMushroomHpBonus(int lvl) {
    const int hpBonus[] = { 1, 2, 3 };
    return hpBonus[std::min(lvl, 2)];
}

int GetMushroomCactusKills(int lvl) {
    return std::min(lvl + 1, 3);
}

float GetMushroomSpawnChance(int lvl) {
    const float chances[] = { 2.0f, 2.5f, 3.0f, 3.5f, 4.5f, 5.0f };
    return chances[std::min(lvl, 5)];
}
