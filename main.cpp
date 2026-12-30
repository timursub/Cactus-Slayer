#include "raylib.h"
#include <vector>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <fstream>

#include "Animation.hpp"
#include "AssetManager.hpp"
#include "Types.hpp"
#include "SaveSystem.hpp"
#include "Cactus.hpp"
#include "Mushroom.hpp"
#include "Knife.hpp"

struct DyingCactus {
    Position pos;
    CactusAnimState state;
    bool hasKnife;
    int knifeCount;
    float timer; // fallback safety timer in case a GIF isn't loaded
    float startDelay;
};

static std::vector<DyingCactus> dyingCactuses;

struct GrowingCactus {
    Position pos;
    float timer;
    int currentFrame;
    int frameDelayCounter;
    int knifeCount;
};

static std::vector<GrowingCactus> growingCactuses;

struct GrowingMushroom {
    Position pos;
    MushroomType type;
    float timer;
};

static std::vector<GrowingMushroom> growingMushrooms;

struct DyingMushroom {
    Position pos;
    MushroomType type;
    CactusAnimState state;
    bool hasKnife;
    int knifeCount;
    float timer;
    float startDelay;
};

static std::vector<DyingMushroom> dyingMushrooms;

struct KnifeHitEffect {
    Position pos;
    CactusAnimState state; // reuses your 4 directional states
    bool hadKnife;
    float timer;
    float startDelay;
    int currentFrame;
    int frameDelayCounter;
};

static std::vector<KnifeHitEffect> knifeHitEffects;



float GetNextPositionStep(float current, float target, float maxDelta) {
    if (current < target) return std::min(current + maxDelta, target);
    if (current > target) return std::max(current - maxDelta, target);
    return target;
}

void ResetGame(GameContext& ctx, const PlayerUpgrades& upgrades) {
    ctx.hero = {1, 1};
    ctx.score = 0;
    ctx.flowers = 0;
    ctx.hp = GetMaxPlayerHp(upgrades.playerHpLvl);
    ctx.shieldEndTime = 0.0f;
    ctx.state = STATE_PLAYING;
    ctx.consecutiveEmptyMoves = 0;


    

    cactuses.clear();
    dyingCactuses.clear();
    growingCactuses.clear();
    mushrooms.clear();
    growingMushrooms.clear();
    dyingMushrooms.clear();
    knifeHitEffects.clear();
    droppedKnives.clear();

    ctx.dashCharges = 3;
    ctx.maxKnives = (upgrades.knifeLvl > 0) ? 2 : 1;
    ctx.availableKnives = ctx.maxKnives;

    // Reset Streak & Grace State
    ctx.streakKills = 0;
    ctx.streakMultiplier = 1.0f;
    ctx.isStreakActive = false;
    ctx.streakTimeRemaining = 0.0f;
    ctx.maxGraceCapacity = 1;
    ctx.currentGraceCharges = ctx.maxGraceCapacity;

    

    // Reset Wave Trackers
    ctx.totalCactiKilled = 0;
    ctx.cycleCount = 0;
    ctx.movesToCactusRespawn = 0;
    ctx.pendingCactusRespawn = false;
    ctx.movesSinceLastCactusKill = 0;

    // Randomly pick cell01.png (0), cell02.png (1), or cell03.png (2) for each of the 9 cells
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            ctx.cellVariants[r][c] = rand() % 3;
        }
    }

    SpawnCactus(ctx.hero);
    if (!cactuses.empty()) {
        Position firstCactus = cactuses.back();
        int knivesOnCell = 0;
        for (const auto& k : droppedKnives) {
            if (k.pos.x == firstCactus.x && k.pos.y == firstCactus.y) {
                knivesOnCell++;
            }
        }
        growingCactuses.push_back({ firstCactus, 0.6f, 0, 0, knivesOnCell });
    }
}


struct TextureButton {
    Rectangle bounds = { 0.0f, 0.0f, 0.0f, 0.0f };
    Texture2D normalTex = { 0 };
    Texture2D pressedTex = { 0 };
    const char* label = "";
    float fontSize = 18.0f;
    Color textColor = WHITE;
    float pressTimer = 0.0f;
    float pressDuration = 0.12f;
    bool pendingAction = false;

    void TriggerPress(bool actionAfter = false) {
        pressTimer = pressDuration;
        pendingAction = actionAfter;
    }

    // Returns true once when the press animation finishes
    bool Update(float dt) {
        if (pressTimer > 0.0f) {
            pressTimer -= dt;
            if (pressTimer <= 0.0f) {
                pressTimer = 0.0f;
                if (pendingAction) {
                    pendingAction = false;
                    return true;
                }
            }
        }
        return false;
    }

    void Draw(Color fallbackColor = DARKGRAY, const char* fallbackLabel = "*") const {
        bool isPressed = (pressTimer > 0.0f);
        Texture2D tex = (isPressed && pressedTex.id > 0) ? pressedTex : normalTex;

        if (tex.id > 0 && tex.width > 0 && tex.height > 0) {
            Rectangle src = { 0.0f, 0.0f, (float)tex.width, (float)tex.height };
            DrawTexturePro(tex, src, bounds, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);

            if (label != nullptr && label[0] != '\0') {
                Vector2 textSize = MeasureTextEx(g_Assets.mainFont, label, fontSize, 1.0f);
                Vector2 textPos = {
                    bounds.x + (bounds.width - textSize.x) * 0.5f,
                    bounds.y + (bounds.height - textSize.y) * 0.5f + (isPressed ? 2.0f : 0.0f)
                };
                DrawTextEx(g_Assets.mainFont, label, textPos, fontSize, 1.0f, textColor);
            }
        } else {
            DrawRectangleRec(bounds, isPressed ? LIGHTGRAY : fallbackColor);
            DrawRectangleLinesEx(bounds, 2, WHITE);
            const char* txt = (label != nullptr && label[0] != '\0') ? label : fallbackLabel;
            Vector2 textSize = MeasureTextEx(g_Assets.mainFont, txt, fontSize, 1.0f);
            Vector2 textPos = {
                bounds.x + (bounds.width - textSize.x) * 0.5f,
                bounds.y + (bounds.height - textSize.y) * 0.5f
            };
            DrawTextEx(g_Assets.mainFont, txt, textPos, fontSize, 1.0f, textColor);
        }
    }
};

struct UpgradeButton {
    Rectangle bounds = { 0.0f, 0.0f, 0.0f, 0.0f };
    float pressTimer = 0.0f;
    float pressDuration = 0.12f;

    void TriggerPress() {
        pressTimer = pressDuration;
    }

    void Update(float dt) {
        if (pressTimer > 0.0f) {
            pressTimer -= dt;
            if (pressTimer < 0.0f) pressTimer = 0.0f;
        }
    }

    void Draw(
        const char* label,
        const std::string& fromStr,
        const std::string& toStr,
        bool hasNext,
        int cost,
        bool maxed,
        int flowersAvailable,
        Texture2D availableTex,
        Texture2D pressedTex,
        Texture2D lockedTex
    ) const {
        bool canAfford = !maxed && (flowersAvailable >= cost);
        bool isPressed = (pressTimer > 0.0f) && canAfford;

        Texture2D tex = { 0 };
        if (!canAfford) {
            tex = lockedTex;
        } else if (isPressed && pressedTex.id > 0) {
            tex = pressedTex;
        } else {
            tex = availableTex;
        }

        if (tex.id > 0 && tex.width > 0 && tex.height > 0) {
            Rectangle src = { 0.0f, 0.0f, (float)tex.width, (float)tex.height };
            DrawTexturePro(tex, src, bounds, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
        } else {
            Color fallback = maxed ? DARKGRAY : (canAfford ? (isPressed ? LIGHTGRAY : DARKGREEN) : GRAY);
            DrawRectangleRec(bounds, fallback);
            DrawRectangleLinesEx(bounds, 2, WHITE);
        }

        float yOffset = isPressed ? 2.0f : 0.0f;

        // Tighter horizontal spacing across the button
        float labelX = bounds.x + 8.0f;
        float valX   = bounds.x + 135.0f;
        float costX  = bounds.x + 220.0f;
        float maxX   = bounds.x + 235.0f;

        float fontSize = 10.0f;
        Color valColor = canAfford ? ORANGE : GOLD;

        DrawTextEx(g_Assets.mainFont, label, Vector2{ labelX, bounds.y + 13.0f + yOffset }, fontSize, 1.0f, BLACK);

        Vector2 valPos = { valX, bounds.y + 13.0f + yOffset };
        DrawTextEx(g_Assets.mainFont, fromStr.c_str(), valPos, fontSize, 0.5f, valColor);

        if (hasNext && !maxed) {
            Vector2 fromSize = MeasureTextEx(g_Assets.mainFont, fromStr.c_str(), fontSize, 0.5f);
            float arrowX = valPos.x + fromSize.x + 5.0f;
            float arrowMidY = valPos.y + fontSize * 0.55f;

            DrawTriangle(
                Vector2{ arrowX, arrowMidY - 2.5f },
                Vector2{ arrowX, arrowMidY + 2.5f },
                Vector2{ arrowX + 4.0f, arrowMidY },
                valColor
            );

            DrawTextEx(g_Assets.mainFont, toStr.c_str(), Vector2{ arrowX + 8.0f, valPos.y }, fontSize, 0.5f, valColor);
        }

        if (maxed) {
            DrawTextEx(g_Assets.mainFont, "MAX", Vector2{ maxX, bounds.y + 13.0f + yOffset }, fontSize, 1.0f, RED);
        } else {
            DrawTextEx(g_Assets.mainFont, TextFormat("%df", cost), Vector2{ costX, bounds.y + 13.0f + yOffset }, fontSize, 1.0f, PINK);
        }
    }
};
int main() 
{
    
    // Seed random number generator
    srand(time(NULL));

    const int gameWidth = 360;
    const int gameHeight = 640;

    constexpr float GRID_ORIGIN_X = 30.0f;
    constexpr float GRID_ORIGIN_Y = 180.0f; // bump this up to shift all 9 cells down
    constexpr float CELL_W = 100.0f;
    constexpr float CELL_H = 130.0f;

    auto GridToCenter = [&](int gx, int gy) -> Vector2 {
        return {
            GRID_ORIGIN_X + gx * CELL_W + CELL_W * 0.5f,
            GRID_ORIGIN_Y + gy * CELL_H + CELL_H * 0.5f
        };
    };

    InitWindow(540, 960, "Cactus Grid - Pixel Edition");
    SetTargetFPS(60);

    LoadAllGameAssets(); // Replaces all individual LoadTexture calls
        
    // Load saved game data
    int highestScore = 0;
    PlayerUpgrades playerUpgrades;
    LoadGameData(highestScore, playerUpgrades);

   

    // Hero initial position (Center)
    Position hero = {1, 1};
    int score = 0;
    int flowers = 0;
    int hp = 5;
    int dashCharges = 0;
    int movesToCactusRespawn = 0;
    int maxKnives = 1;        
    int availableKnives = 1;  
    const int MAX_DASH_CHARGES = 3; // Max dash charges
    GameState gameState = STATE_PLAYING;
    bool isDying = false;
    float deathScreenTimer = 0.0f;
    float logoFreezeTimer = 0.0f;
    const float logoFreezeDuration = 1.5f;
    bool logoIsFrozen = false;
    const float deathScreenDelay = 1.0f;
    float shieldEndTime = 0; 
    //chack if we need new cactus
    bool pendingCactusRespawn = false; 
    //cahck if we need new mushroom
    int movesSinceLastCactusKill = 0;

    //Kill streak variables
    int streakKills = 0;
    float streakMultiplier = 1.0f;
    bool isStreakActive = false;
    float streakTimeRemaining = 5.0f;

    int maxGraceCapacity = 1;     // Upgradable in shop (1, 2, 3...)
    int currentGraceCharges = 1;   // Remaining grace steps in current run
    int cellVariants[3][3] = { {0} };

    // Persistent Saved Data
    int totalFlowers = LoadStorageValue(STORAGE_POS_FLOWERS);

    // Load saved game data
    RenderTexture2D target = LoadRenderTexture(gameWidth, gameHeight);
    SetTextureFilter(target.texture, TEXTURE_FILTER_POINT);


    Vector2 currentVisualPos = GridToCenter(hero.x, hero.y);

    // Movement speed in pixels per second (we can tweak this later!)
    float moveSpeed = 1000.0f;


    // App State Flags
    AppScene currentScene = SCENE_MAIN_MENU;
    float volume = 0.8f;
    bool isPaused = false;
    bool showSettings = false;

    GameContext gameCtx;
/*
    playerUpgrades.playerHpLvl     = 5; // 8 Max HP
    playerUpgrades.shieldLvl       = 5; // 7s Shield
    playerUpgrades.hpMushroomLvl   = 2; // +3 HP Mushroom
    playerUpgrades.killMushroomLvl = 2; // 3 Cacti Mushroom
    playerUpgrades.mushSpawnRateLvl= 5; // 7% Spawn Rate
    playerUpgrades.knifeLvl        = 1; // 2 Knives Enabled
    totalFlowers                   = 99999; // Infinite Flowers
*/
    // Add this right after initializing your local variables in main()
    auto SyncVarsFromContext = [&]() {
        hero = gameCtx.hero;
        score = gameCtx.score;
        flowers = gameCtx.flowers;
        hp = gameCtx.hp;
        dashCharges = gameCtx.dashCharges;
        availableKnives = gameCtx.availableKnives;
        maxKnives = gameCtx.maxKnives;
        shieldEndTime = gameCtx.shieldEndTime;
        gameState = gameCtx.state;
        movesSinceLastCactusKill = gameCtx.movesSinceLastCactusKill;
        isDying = false;
        deathScreenTimer = 0.0f;

        streakKills = gameCtx.streakKills;
        streakMultiplier = gameCtx.streakMultiplier;
        isStreakActive = gameCtx.isStreakActive;
        streakTimeRemaining = gameCtx.streakTimeRemaining;
        currentGraceCharges = gameCtx.currentGraceCharges;
        maxGraceCapacity = gameCtx.maxGraceCapacity;
        

        movesToCactusRespawn = gameCtx.movesToCactusRespawn;
        pendingCactusRespawn = gameCtx.pendingCactusRespawn;
        movesSinceLastCactusKill = gameCtx.movesSinceLastCactusKill;

        for (int r = 0; r < 3; r++) {
            for (int c = 0; c < 3; c++) {
                cellVariants[r][c] = gameCtx.cellVariants[r][c];
            }
        }
    };

    auto SyncContextFromVars = [&]() {
        gameCtx.hero = hero;
        gameCtx.score = score;
        gameCtx.flowers = flowers;
        gameCtx.hp = hp;
        gameCtx.dashCharges = dashCharges;
        gameCtx.availableKnives = availableKnives;
        gameCtx.maxKnives = maxKnives;
        gameCtx.shieldEndTime = shieldEndTime;
        gameCtx.state = gameState;
        gameCtx.movesSinceLastCactusKill = movesSinceLastCactusKill;

        gameCtx.streakKills = streakKills;
        gameCtx.streakMultiplier = streakMultiplier;
        gameCtx.isStreakActive = isStreakActive;
        gameCtx.streakTimeRemaining = streakTimeRemaining;
        gameCtx.currentGraceCharges = currentGraceCharges;
        gameCtx.maxGraceCapacity = maxGraceCapacity;

        gameCtx.movesToCactusRespawn = movesToCactusRespawn;
        gameCtx.pendingCactusRespawn = pendingCactusRespawn;
        gameCtx.movesSinceLastCactusKill = movesSinceLastCactusKill;

        for (int r = 0; r < 3; r++) {
            for (int c = 0; c < 3; c++) {
                gameCtx.cellVariants[r][c] = cellVariants[r][c];
            }
        }
    };

    auto ResetDyingCactusSprite = [&](CactusAnimState state, bool hadKnife) {
        switch (state) {
            case CACTUS_DEAD_NORMAL:
                if (hadKnife && g_Assets.cactusDeathKnife.texture.id > 0) g_Assets.cactusDeathKnife.Reset();
                else if (g_Assets.cactusDeath.texture.id > 0) g_Assets.cactusDeath.Reset();
                break;
            case CACTUS_DEAD_KNIFE_TOP_RIGHT:
                if (hadKnife && g_Assets.cactusDeadKnifeTopRightOnKnife.texture.id > 0) g_Assets.cactusDeadKnifeTopRightOnKnife.Reset();
                else if (g_Assets.cactusDeadKnifeTopRight.texture.id > 0) g_Assets.cactusDeadKnifeTopRight.Reset();
                break;
            case CACTUS_DEAD_KNIFE_TOP_LEFT:
                if (hadKnife && g_Assets.cactusDeadKnifeTopLeftOnKnife.texture.id > 0) g_Assets.cactusDeadKnifeTopLeftOnKnife.Reset();
                else if (g_Assets.cactusDeadKnifeTopLeft.texture.id > 0) g_Assets.cactusDeadKnifeTopLeft.Reset();
                break;
            case CACTUS_DEAD_KNIFE_DOWN_LEFT:
                if (hadKnife && g_Assets.cactusDeadKnifeDownLeftOnKnife.texture.id > 0) g_Assets.cactusDeadKnifeDownLeftOnKnife.Reset();
                else if (g_Assets.cactusDeadKnifeDownLeft.texture.id > 0) g_Assets.cactusDeadKnifeDownLeft.Reset();
                break;
            case CACTUS_DEAD_KNIFE_DOWN_RIGHT:
                if (hadKnife && g_Assets.cactusDeadKnifeDownRightOnKnife.texture.id > 0) g_Assets.cactusDeadKnifeDownRightOnKnife.Reset();
                else if (g_Assets.cactusDeadKnifeDownRight.texture.id > 0) g_Assets.cactusDeadKnifeDownRight.Reset();
                break;
            default:
                break;
        }
    };

    auto SpawnDyingCactus = [&](Position pos, CactusAnimState state, bool hadKnife, float delay = 0.0f, int knifeCount = -1) {
        if (delay <= 0.0f) {
            ResetDyingCactusSprite(state, hadKnife);
        }
        int resolvedKnives = (knifeCount >= 0) ? knifeCount : (hadKnife ? 1 : 0);
        dyingCactuses.push_back({ pos, state, hadKnife, resolvedKnives, 0.35f, delay });
    };

    

    auto HasDroppedKnifeAt = [&](Position pos) -> bool {
        for (const auto& k : droppedKnives) {
            if (k.pos.x == pos.x && k.pos.y == pos.y) return true;
        }
        return false;
    };

    auto CountDroppedKnivesAt = [&](Position pos) -> int {
        int count = 0;
        for (const auto& k : droppedKnives) {
            if (k.pos.x == pos.x && k.pos.y == pos.y) count++;
        }
        return count;
    };

    auto TryDropKnifeAt = [&](Position pos) {
        if (pos.x < 0 || pos.x > 2 || pos.y < 0 || pos.y > 2) return;
        if (CountDroppedKnivesAt(pos) < 2) {
            droppedKnives.push_back({ pos });
        }
    };

    auto SpawnCactusWithGrow = [&](Position avoidHero) {
        size_t before = cactuses.size();
        SpawnCactus(avoidHero);
        if (cactuses.size() > before) {
            Position spawned = cactuses.back();
            int knivesOnCell = CountDroppedKnivesAt(spawned);
            growingCactuses.erase(
                std::remove_if(growingCactuses.begin(), growingCactuses.end(),
                    [&](const GrowingCactus& gc) { return gc.pos.x == spawned.x && gc.pos.y == spawned.y; }),
                growingCactuses.end()
            );
            growingCactuses.push_back({ spawned, 0.45f, 0, 0, knivesOnCell });
        }
    };

    auto GetMushroomVisualSet = [&](MushroomType type) -> MushroomVisualSet& {
        if (type == MSH_HP) return g_Assets.mushHp;
        if (type == MSH_SHIELD) return g_Assets.mushShield;
        return g_Assets.mushKill;
    };

    auto ResetDyingMushroomSprite = [&](MushroomType type, CactusAnimState state, bool hadKnife) {
        MushroomVisualSet& set = GetMushroomVisualSet(type);
        switch (state) {
            case CACTUS_DEAD_NORMAL:
                if (hadKnife && set.deathKnife.texture.id > 0) set.deathKnife.Reset();
                else if (set.death.texture.id > 0) set.death.Reset();
                break;
            case CACTUS_DEAD_KNIFE_TOP_RIGHT:
                if (hadKnife && set.deadTopRightOnKnife.texture.id > 0) set.deadTopRightOnKnife.Reset();
                else if (set.deadTopRight.texture.id > 0) set.deadTopRight.Reset();
                break;
            case CACTUS_DEAD_KNIFE_TOP_LEFT:
                if (hadKnife && set.deadTopLeftOnKnife.texture.id > 0) set.deadTopLeftOnKnife.Reset();
                else if (set.deadTopLeft.texture.id > 0) set.deadTopLeft.Reset();
                break;
            case CACTUS_DEAD_KNIFE_DOWN_LEFT:
                if (hadKnife && set.deadDownLeftOnKnife.texture.id > 0) set.deadDownLeftOnKnife.Reset();
                else if (set.deadDownLeft.texture.id > 0) set.deadDownLeft.Reset();
                break;
            case CACTUS_DEAD_KNIFE_DOWN_RIGHT:
                if (hadKnife && set.deadDownRightOnKnife.texture.id > 0) set.deadDownRightOnKnife.Reset();
                else if (set.deadDownRight.texture.id > 0) set.deadDownRight.Reset();
                break;
            default:
                break;
        }
    };

    auto SpawnDyingMushroom = [&](Position pos, MushroomType type, CactusAnimState state, bool hadKnife, float delay = 0.0f, int knifeCount = -1) {
        if (delay <= 0.0f) {
            ResetDyingMushroomSprite(type, state, hadKnife);
        }
        int resolvedKnives = (knifeCount >= 0) ? knifeCount : (hadKnife ? 1 : 0);
        dyingMushrooms.push_back({ pos, type, state, hadKnife, resolvedKnives, 0.35f, delay });
    };

    auto SpawnMushroomWithGrow = [&](Position avoidHero) {
        size_t before = mushrooms.size();
        SpawnMushroom(avoidHero);
        if (mushrooms.size() > before) {
            const auto& spawned = mushrooms.back();
            MushroomVisualSet& set = GetMushroomVisualSet(spawned.type);
            int knivesOnCell = CountDroppedKnivesAt(spawned.pos);

            if (knivesOnCell >= 2 && set.growTwoKnives.texture.id > 0) {
                set.growTwoKnives.Reset();
            } else if (knivesOnCell == 1 && set.growOneKnife.texture.id > 0) {
                set.growOneKnife.Reset();
            } else if (set.grow.texture.id > 0) {
                set.grow.Reset();
            }

            growingMushrooms.push_back({ spawned.pos, spawned.type, 0.45f });
        }
    };

    // UI Buttons & Layout Rectangles
  TextureButton playButton = {
        { 100.0f, 340.0f, 160.0f, 50.0f },
        g_Assets.playBtnNormal,
        g_Assets.playBtnPressed,
        "Play", 18.0f, BLACK
    };

    TextureButton upgradesButton = {
        { 100.0f, 420.0f, 160.0f, 50.0f },
        g_Assets.upgradesBtnNormal,
        g_Assets.upgradesBtnPressed,
        "Upgrades", 16.0f, BLACK
    };

    TextureButton settingsButton = {
        { (float)gameWidth - 52.0f, 20.0f, 35.0f, 35.0f },
        g_Assets.settingsBtnNormal,
        g_Assets.settingsBtnPressed,
        "", 18.0f, WHITE
    };

    TextureButton pauseButton = {
        { (float)gameWidth - 38.0f, 30.0f, 31.0f, 31.0f },
        g_Assets.pauseBtnNormal,
        g_Assets.pauseBtnPressed,
        "", 18.0f, WHITE
    };
    Rectangle backBtn = { 15, 15, 70, 30 };
    TextureButton shopBackButton = {
        { 13.0f, 32.0f, 45.0f, 25.0f },
        g_Assets.shopBackBtnNormal,
        g_Assets.shopBackBtnPressed,
        "", 14.0f, WHITE
    };
    

    Rectangle proceedBtn = { 100, 220, 160, 45 };
    Rectangle pauseSettingsBtn = { 100, 280, 160, 45 };
    Rectangle exitBtn = { 100, 340, 160, 45 };

    Rectangle kbBtn = { 50, 200, 120, 40 };
    Rectangle msBtn = { 190, 200, 120, 40 };
    Rectangle volBar = { 50, 310, 260, 20 };          // Universal back button

    // Shop UI Button Layouts
    UpgradeButton btnPlayerHp  = { { 37, 90,  290, 40 } };
    UpgradeButton btnShield    = { { 37, 140, 290, 40 } };
    UpgradeButton btnMushHp    = { { 37, 190, 290, 40 } };
    UpgradeButton btnSpawnRate = { { 37, 240, 290, 40 } };
    UpgradeButton btnMushKill  = { { 37, 290, 290, 40 } };
    UpgradeButton btnKnives    = { { 37, 340, 290, 40 } };

    // Game Over UI Buttons
    Rectangle restartBtn = { 80, 360, 200, 50 };
    Rectangle exitGameBtn = { 80, 420, 200, 50 }; // Placed directly below restart
    
    // Spawn first Cactus
    ResetGame(gameCtx, playerUpgrades);
    SyncVarsFromContext();
    isDying = false;
    deathScreenTimer = 0.0f;
    g_Assets.playerDeath.Reset();
    g_Assets.currentHeroState = PLAYER_ANIM_IDLE;
    currentVisualPos = GridToCenter(hero.x, hero.y);

    
    Vector2 rawMouse = { 0 };
    Vector2 mousePoint = { 0 };

    // Lambda to draw base background + optional grid cells + active scene overlay layer
    auto DrawBackgroundWithOverlay = [&](Texture2D overlayTex, bool drawCells = false) {
        // 1. Base background
        DrawTexturePro(
            g_Assets.bgMain,
            Rectangle{ 0.0f, 0.0f, (float)g_Assets.bgMain.width, (float)g_Assets.bgMain.height },
            Rectangle{ 0.0f, 0.0f, (float)gameWidth, (float)gameHeight },
            Vector2{ 0.0f, 0.0f }, 0.0f, WHITE
        );

        // 2. Cell sprites underneath the scene overlay
        if (drawCells) {
            for (int r = 0; r < 3; r++) {
                for (int c = 0; c < 3; c++) {
                    Rectangle cellRec = {
                        GRID_ORIGIN_X + c * CELL_W,
                        GRID_ORIGIN_Y + r * CELL_H,
                        CELL_W,
                        CELL_H
                    };
                    int variant = cellVariants[r][c];
                    if (variant < 0 || variant > 2) variant = 0;

                    Texture2D cellTex = g_Assets.cellTextures[variant];
                    if (cellTex.id > 0) {
                        DrawTexturePro(
                            cellTex,
                            Rectangle{ 0.0f, 0.0f, (float)cellTex.width, (float)cellTex.height },
                            cellRec,
                            Vector2{ 0.0f, 0.0f },
                            0.0f,
                            WHITE
                        );
                    }
                }
            }
        }

        // 3. Scene overlay layer
        if (overlayTex.id > 0) {
            DrawTexturePro(
                overlayTex,
                Rectangle{ 0.0f, 0.0f, (float)overlayTex.width, (float)overlayTex.height },
                Rectangle{ 0.0f, 0.0f, (float)gameWidth, (float)gameHeight },
                Vector2{ 0.0f, 0.0f }, 0.0f, WHITE
            );
        }
    };

    
        // GAME LOOP
    while (!WindowShouldClose()) 
    {
        float dt = GetFrameTime();

        // Update animation frame timers every frame
        UpdateAssetAnimations(dt);

        // update pause button 
        if (pauseButton.Update(dt)) {
            isPaused = true;
        }
        if (playButton.Update(dt)) {
            ResetGame(gameCtx, playerUpgrades);
            SyncVarsFromContext();
            isDying = false;
            deathScreenTimer = 0.0f;
            g_Assets.playerDeath.Reset();
            g_Assets.currentHeroState = PLAYER_ANIM_IDLE;
            currentVisualPos = GridToCenter(hero.x, hero.y);
            currentScene = SCENE_GAME;
        }
        if (upgradesButton.Update(dt)) {
            currentScene = SCENE_UPGRADES;
        }
        if (settingsButton.Update(dt)) {
            showSettings = true;
        }

        if (shopBackButton.Update(dt)) {
            currentScene = SCENE_MAIN_MENU;
            g_Assets.menuLogoAnim.Reset();
            logoIsFrozen = false;
            logoFreezeTimer = 0.0f;
        }

        btnPlayerHp.Update(dt);
        btnShield.Update(dt);
        btnMushHp.Update(dt);
        btnSpawnRate.Update(dt);
        btnMushKill.Update(dt);
        btnKnives.Update(dt);

        // Tick dying cactus view models and remove once finished
        for (auto it = dyingCactuses.begin(); it != dyingCactuses.end(); ) {
            if (it->startDelay > 0.0f) {
                it->startDelay -= dt;
                if (it->startDelay <= 0.0f) {
                    it->startDelay = 0.0f;
                    ResetDyingCactusSprite(it->state, it->hasKnife);
                }
                ++it;
                continue;
            }

            it->timer -= dt;
            if (it->timer <= 0.0f) {
                it = dyingCactuses.erase(it);
            } else {
                ++it;
            }
        }

        for (auto it = growingCactuses.begin(); it != growingCactuses.end(); ) {
            it->timer -= dt;

            AnimatedSprite* sprite = &g_Assets.cactusGrow;
            if (it->knifeCount >= 2 && g_Assets.cactusGrowTwoKnives.texture.id > 0) {
                sprite = &g_Assets.cactusGrowTwoKnives;
            } else if (it->knifeCount == 1 && g_Assets.cactusGrowOneKnife.texture.id > 0) {
                sprite = &g_Assets.cactusGrowOneKnife;
            }

            if (sprite->totalFrames > 1 && sprite->frameDelay > 0) {
                it->frameDelayCounter++;
                if (it->frameDelayCounter >= sprite->frameDelay) {
                    it->frameDelayCounter = 0;
                    if (it->currentFrame + 1 < sprite->totalFrames) {
                        it->currentFrame++;
                    }
                }
            }

            if (it->timer <= 0.0f) {
                it = growingCactuses.erase(it);
            } else {
                ++it;
            }
        }

        for (auto it = growingMushrooms.begin(); it != growingMushrooms.end(); ) {
            it->timer -= dt;
            if (it->timer <= 0.0f) {
                it = growingMushrooms.erase(it);
            } else {
                ++it;
            }
        }

        for (auto it = dyingMushrooms.begin(); it != dyingMushrooms.end(); ) {
            if (it->startDelay > 0.0f) {
                it->startDelay -= dt;
                if (it->startDelay <= 0.0f) {
                    it->startDelay = 0.0f;
                    ResetDyingMushroomSprite(it->type, it->state, it->hasKnife);
                }
                ++it;
                continue;
            }

            it->timer -= dt;
            if (it->timer <= 0.0f) {
                it = dyingMushrooms.erase(it);
            } else {
                ++it;
            }
        }

        for (auto it = knifeHitEffects.begin(); it != knifeHitEffects.end(); ) {
            if (it->startDelay > 0.0f) {
                it->startDelay -= dt;
                ++it;
                continue;
            }

            auto& kv = g_Assets.knifeCellVisuals;
            AnimatedSprite* sprite = nullptr;
            switch (it->state) {
                case CACTUS_DEAD_KNIFE_TOP_RIGHT:
                    sprite = it->hadKnife ? &kv.hitTopRightOnKnife : &kv.hitTopRight;
                    break;
                case CACTUS_DEAD_KNIFE_TOP_LEFT:
                    sprite = it->hadKnife ? &kv.hitTopLeftOnKnife : &kv.hitTopLeft;
                    break;
                case CACTUS_DEAD_KNIFE_DOWN_LEFT:
                    sprite = it->hadKnife ? &kv.hitDownLeftOnKnife : &kv.hitDownLeft;
                    break;
                case CACTUS_DEAD_KNIFE_DOWN_RIGHT:
                default:
                    sprite = it->hadKnife ? &kv.hitDownRightOnKnife : &kv.hitDownRight;
                    break;
            }

            if (sprite != nullptr && sprite->totalFrames > 1 && sprite->frameDelay > 0) {
                it->frameDelayCounter++;
                if (it->frameDelayCounter >= sprite->frameDelay) {
                    it->frameDelayCounter = 0;
                    if (it->currentFrame + 1 < sprite->totalFrames) {
                        it->currentFrame++;
                    }
                }
            }

            it->timer -= dt;
            if (it->timer <= 0.0f) {
                it = knifeHitEffects.erase(it);
            } else {
                ++it;
            }
        }

        // Target pixel coordinates of hero's current logical grid tile
        // 1. Target pixel coordinates of hero's current logical grid tile
        Vector2 targetVisualPos = GridToCenter(hero.x, hero.y);

        // 2. Compute delta and remaining distance
        float slideDx = targetVisualPos.x - currentVisualPos.x;
        float slideDy = targetVisualPos.y - currentVisualPos.y;
        float slideDist = std::abs(slideDx) + std::abs(slideDy);

       // 3. Keep movement state active during slide without interrupting attack, dash, or throw animations
        bool isSpecialAnimState = (g_Assets.currentHeroState == PLAYER_ANIM_DEAD             ||
                                   g_Assets.currentHeroState == PLAYER_ANIM_FALL             ||
                                   g_Assets.currentHeroState == PLAYER_ANIM_TAKE_DAMAGE      ||
                                   g_Assets.currentHeroState == PLAYER_ANIM_ATTACK_RIGHT     ||    
                                   g_Assets.currentHeroState == PLAYER_ANIM_ATTACK_LEFT      ||
                                   g_Assets.currentHeroState == PLAYER_ANIM_ATTACK_UP        ||
                                   g_Assets.currentHeroState == PLAYER_ANIM_ATTACK_DOWN      ||
                                   g_Assets.currentHeroState == PLAYER_ANIM_DASH_RIGHT       ||
                                   g_Assets.currentHeroState == PLAYER_ANIM_DASH_LEFT        ||
                                   g_Assets.currentHeroState == PLAYER_ANIM_DASH_UP          ||
                                   g_Assets.currentHeroState == PLAYER_ANIM_DASH_DOWN        ||
                                   g_Assets.currentHeroState == PLAYER_ANIM_THROW_UP_RIGHT   ||
                                   g_Assets.currentHeroState == PLAYER_ANIM_THROW_UP_LEFT    ||
                                   g_Assets.currentHeroState == PLAYER_ANIM_THROW_DOWN_RIGHT ||
                                   g_Assets.currentHeroState == PLAYER_ANIM_THROW_DOWN_LEFT);
        if (!isSpecialAnimState) {
            if (slideDist > 2.0f) {
                bool isMovingState = (g_Assets.currentHeroState == PLAYER_ANIM_MOVE_RIGHT ||
                                      g_Assets.currentHeroState == PLAYER_ANIM_MOVE_LEFT  ||
                                      g_Assets.currentHeroState == PLAYER_ANIM_MOVE_UP    ||
                                      g_Assets.currentHeroState == PLAYER_ANIM_MOVE_DOWN);

                if (!isMovingState) {
                    if (std::abs(slideDx) > std::abs(slideDy)) {
                        if (slideDx > 0) SetPlayerAnimationState(PLAYER_ANIM_MOVE_RIGHT, 0.25f);
                        else             SetPlayerAnimationState(PLAYER_ANIM_MOVE_LEFT, 0.25f);
                    } else {
                        if (slideDy > 0) SetPlayerAnimationState(PLAYER_ANIM_MOVE_DOWN, 0.25f);
                        else             SetPlayerAnimationState(PLAYER_ANIM_MOVE_UP, 0.25f);
                    }
                }
            } else {
                // Once destination tile is reached, return state to idle if still in movement state
                if (g_Assets.currentHeroState == PLAYER_ANIM_MOVE_RIGHT ||
                    g_Assets.currentHeroState == PLAYER_ANIM_MOVE_LEFT  ||
                    g_Assets.currentHeroState == PLAYER_ANIM_MOVE_UP    ||
                    g_Assets.currentHeroState == PLAYER_ANIM_MOVE_DOWN) {
                    g_Assets.currentHeroState = PLAYER_ANIM_IDLE;
                }
            }
        }

        // 4. Smoothly step visual position toward target grid tile
        currentVisualPos.x = GetNextPositionStep(currentVisualPos.x, targetVisualPos.x, moveSpeed * dt);
        currentVisualPos.y = GetNextPositionStep(currentVisualPos.y, targetVisualPos.y, moveSpeed * dt);

        
        // Re-assign existing variables without re-declaring Vector2
        rawMouse = GetMousePosition();
        mousePoint = 
        {
            rawMouse.x * ((float)gameWidth / GetScreenWidth()),
            rawMouse.y * ((float)gameHeight / GetScreenHeight())
        };

        switch (currentScene) 
        {
            case SCENE_MAIN_MENU: 
            {
                if (g_Assets.menuLogoAnim.texture.id > 0) {
                    if (!logoIsFrozen) {
                        g_Assets.menuLogoAnim.Update();
                        if (g_Assets.menuLogoAnim.isFinished) {
                            logoIsFrozen = true;
                            logoFreezeTimer = 0.0f;
                            g_Assets.menuLogoAnim.currentFrame = 0;
                        }
                    } else {
                        logoFreezeTimer += GetFrameTime();
                        g_Assets.menuLogoAnim.currentFrame = 0;
                        if (logoFreezeTimer >= logoFreezeDuration) {
                            logoIsFrozen = false;
                            logoFreezeTimer = 0.0f;
                            g_Assets.menuLogoAnim.Reset();
                        }
                    }
                }
                // 1. If Settings is open over Main Menu, handle Settings input ONLY
                if (showSettings) {
                    if (CheckCollisionPointRec(mousePoint, backBtn) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                        showSettings = false; // Close settings overlay
                    }
                    
                    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mousePoint, volBar)) {
                        volume = (mousePoint.x - volBar.x) / volBar.width;
                        if (volume < 0.0f) volume = 0.0f;
                        if (volume > 1.0f) volume = 1.0f;
                    }
                } 
                // 2. Base Main Menu buttons (ONLY active when Settings is closed)
                else {
                    if (!playButton.pendingAction && CheckCollisionPointRec(mousePoint, playButton.bounds) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                        playButton.TriggerPress(true);
                    }
                    if (!upgradesButton.pendingAction && CheckCollisionPointRec(mousePoint, upgradesButton.bounds) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                        upgradesButton.TriggerPress(true);
                    }
                    if (!settingsButton.pendingAction && CheckCollisionPointRec(mousePoint, settingsButton.bounds) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                        settingsButton.TriggerPress(true);
                    }
                }
                break;
            }

            case SCENE_UPGRADES: 
            {
                if (!shopBackButton.pendingAction &&
                    CheckCollisionPointRec(mousePoint, shopBackButton.bounds) &&
                    IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    shopBackButton.TriggerPress(true);
                }

                    // Shield Upgrade Click
                if (CheckCollisionPointRec(mousePoint, btnShield.bounds) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    int cost = GetStandardUpgradeCost(playerUpgrades.shieldLvl);
                    if (playerUpgrades.shieldLvl < 5 && totalFlowers >= cost) {
                        totalFlowers -= cost;
                        playerUpgrades.shieldLvl++;
                        btnShield.TriggerPress();
                        SaveStorageValue(STORAGE_POS_FLOWERS, totalFlowers);
                        SaveGameData(highestScore, playerUpgrades);
                    }
                }

                // Max HP Upgrade Click
                if (CheckCollisionPointRec(mousePoint, btnPlayerHp.bounds) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    int cost = GetStandardUpgradeCost(playerUpgrades.playerHpLvl);
                    if (playerUpgrades.playerHpLvl < 5 && totalFlowers >= cost) {
                        totalFlowers -= cost;
                        playerUpgrades.playerHpLvl++;
                        btnPlayerHp.TriggerPress();
                        SaveStorageValue(STORAGE_POS_FLOWERS, totalFlowers);
                        SaveGameData(highestScore, playerUpgrades);
                    }
                }

                // Mushroom HP Upgrade Click
                if (CheckCollisionPointRec(mousePoint, btnMushHp.bounds) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    int cost = GetStandardUpgradeCost(playerUpgrades.hpMushroomLvl);
                    if (playerUpgrades.hpMushroomLvl < 2 && totalFlowers >= cost) {
                        totalFlowers -= cost;
                        playerUpgrades.hpMushroomLvl++;
                        btnMushHp.TriggerPress();
                        SaveStorageValue(STORAGE_POS_FLOWERS, totalFlowers);
                        SaveGameData(highestScore, playerUpgrades);
                    }
                }

                // Mushroom Cactus Kill Upgrade Click
                if (CheckCollisionPointRec(mousePoint, btnMushKill.bounds) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    int cost = GetKillMushroomCost(playerUpgrades.killMushroomLvl);
                    if (playerUpgrades.killMushroomLvl < 2 && totalFlowers >= cost) {
                        totalFlowers -= cost;
                        playerUpgrades.killMushroomLvl++;
                        btnMushKill.TriggerPress();
                        SaveStorageValue(STORAGE_POS_FLOWERS, totalFlowers);
                        SaveGameData(highestScore, playerUpgrades);
                    }
                }

                // Spawn Rate Upgrade Click
                if (CheckCollisionPointRec(mousePoint, btnSpawnRate.bounds) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    int cost = GetStandardUpgradeCost(playerUpgrades.mushSpawnRateLvl);
                    if (playerUpgrades.mushSpawnRateLvl < 5 && totalFlowers >= cost) {
                        totalFlowers -= cost;
                        playerUpgrades.mushSpawnRateLvl++;
                        btnSpawnRate.TriggerPress();
                        SaveStorageValue(STORAGE_POS_FLOWERS, totalFlowers);
                        SaveGameData(highestScore, playerUpgrades);
                    }
                }

                // 2 Knives Upgrade Click
                if (CheckCollisionPointRec(mousePoint, btnKnives.bounds) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    int cost = 5000;
                    if (playerUpgrades.knifeLvl < 1 && totalFlowers >= cost) {
                        totalFlowers -= cost;
                        playerUpgrades.knifeLvl = 1;
                        btnKnives.TriggerPress();
                        SaveStorageValue(STORAGE_POS_FLOWERS, totalFlowers);
                        SaveGameData(highestScore, playerUpgrades);
                    }
                }
                break;
            }

            case SCENE_GAME: 
            {
                // 1. SETTINGS OVERLAY INPUTS (Highest Priority - opens over pause)
                if (showSettings) {
                    if (CheckCollisionPointRec(mousePoint, backBtn) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                        showSettings = false; // Closes settings overlay, returning focus to Pause menu
                    }
                    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mousePoint, volBar)) {
                        volume = (mousePoint.x - volBar.x) / volBar.width;
                        if (volume < 0.0f) volume = 0.0f;
                        if (volume > 1.0f) volume = 1.0f;
                    }
                }
                // 2. PAUSE OVERLAY INPUTS
                else if (isPaused) {
                    if (CheckCollisionPointRec(mousePoint, proceedBtn) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                        isPaused = false; // Resumes gameplay
                    }
                    if (CheckCollisionPointRec(mousePoint, pauseSettingsBtn) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                        showSettings = true; // Opens settings overlay on top of pause
                    }
                    if (CheckCollisionPointRec(mousePoint, exitBtn) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                        isPaused = false;
                        isDying = false;
                        deathScreenTimer = 0.0f;
                        g_Assets.playerDeath.Reset();
                        g_Assets.currentHeroState = PLAYER_ANIM_IDLE;
                        currentScene = SCENE_MAIN_MENU;
                        g_Assets.menuLogoAnim.Reset();
                        logoIsFrozen = false;
                        logoFreezeTimer = 0.0f;
                    }
                }
                // 3. GAMEPLAY INPUTS (Only evaluates when NO overlays are open)
                else {
                    // Toggle Pause Menu with Gear Button or ESC Key
                    if (IsKeyPressed(KEY_ESCAPE)) {
                        isPaused = true;
                    } else if (gameState != STATE_GAME_OVER && !pauseButton.pendingAction &&
                            CheckCollisionPointRec(mousePoint, pauseButton.bounds) &&
                            IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                        pauseButton.TriggerPress(true);
                    }

                    bool isFalling = (g_Assets.currentHeroState == PLAYER_ANIM_FALL &&
                                      (g_Assets.animStateTimer > 0.0f || !g_Assets.playerFall.isFinished));

                    if (gameState == STATE_PLAYING && !isDying && !isFalling) {   
                                    // INPUT AND MOVEMENT
                        Position nextHeroPos = hero;
                        bool moved = false;
                        bool isDash = false;
                        // Space key held down and shield not active
                        bool canDash = ((IsKeyDown(KEY_SPACE) || IsKeyPressed(KEY_SPACE)) && !IsShieldActive(shieldEndTime)) && (dashCharges > 0); 
                        
                        // KEYBOARD INPUTS
                        if (IsKeyPressed(KEY_D)) {
                            if (canDash && hero.x == 0) {
                                nextHeroPos.x = 2; moved = true; isDash = true;
                                g_Assets.playerDashSide.Reset();
                                SetPlayerAnimationState(PLAYER_ANIM_DASH_RIGHT, 0.35f);
                            } else if (hero.x < 2) {
                                nextHeroPos.x++; moved = true;
                                SetPlayerAnimationState(PLAYER_ANIM_MOVE_RIGHT, 0.25f);
                            }
                        }
                        if (IsKeyPressed(KEY_A)) {
                            if (canDash && hero.x == 2) {
                                nextHeroPos.x = 0; moved = true; isDash = true;
                                g_Assets.playerDashSide.Reset();
                                SetPlayerAnimationState(PLAYER_ANIM_DASH_LEFT, 0.35f);
                            } else if (hero.x > 0) {
                                nextHeroPos.x--; moved = true;
                                SetPlayerAnimationState(PLAYER_ANIM_MOVE_LEFT, 0.25f);
                            }
                        }
                        if (IsKeyPressed(KEY_S)) {
                            if (canDash && hero.y == 0) {
                                nextHeroPos.y = 2; moved = true; isDash = true;
                                g_Assets.playerDashDown.Reset();
                                SetPlayerAnimationState(PLAYER_ANIM_DASH_DOWN, 0.35f);
                            } else if (hero.y < 2) {
                                nextHeroPos.y++; moved = true;
                                SetPlayerAnimationState(PLAYER_ANIM_MOVE_DOWN, 0.25f);
                            }
                        }
                        if (IsKeyPressed(KEY_W)) {
                            if (canDash && hero.y == 2) {
                                nextHeroPos.y = 0; moved = true; isDash = true;
                                g_Assets.playerDashUp.Reset();
                                SetPlayerAnimationState(PLAYER_ANIM_DASH_UP, 0.35f);
                            } else if (hero.y > 0) {
                                nextHeroPos.y--; moved = true;
                                SetPlayerAnimationState(PLAYER_ANIM_MOVE_UP, 0.25f);
                            }
                        }

                        auto CanThrowKnifeInDir = [&](Position from, Position dir) -> bool {
                            int nx = from.x + dir.x;
                            int ny = from.y + dir.y;
                            return (nx >= 0 && nx <= 2 && ny >= 0 && ny <= 2);
                        };

                        // Knife Input
                        bool threwKnife = false;
                        Position knifeDir = {0, 0};

                        
                        // Only allow throwing if player has a knife and hasn't moved this frame
                        if (availableKnives > 0 && !moved) {
                            Position candidateDir = { 0, 0 };
                            if (IsKeyPressed(KEY_Q)) candidateDir = { -1, -1 };
                            if (IsKeyPressed(KEY_E)) candidateDir = {  1, -1 };
                            if (IsKeyPressed(KEY_Z)) candidateDir = { -1,  1 };
                            if (IsKeyPressed(KEY_C)) candidateDir = {  1,  1 };

                            if ((candidateDir.x != 0 || candidateDir.y != 0) && CanThrowKnifeInDir(hero, candidateDir)) {
                                knifeDir = candidateDir;
                                threwKnife = true;
                            }
                        }

                       // MOUSE / TOUCHSCREEN INPUT
                        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !moved && !threwKnife) {
                            for (int r = 0; r < 3; r++) {
                                for (int c = 0; c < 3; c++) {
                                    Rectangle tileRec = {
                                        GRID_ORIGIN_X + c * CELL_W,
                                        GRID_ORIGIN_Y + r * CELL_H,
                                        CELL_W,
                                        CELL_H
                                    };
                                    if (CheckCollisionPointRec(mousePoint, tileRec)) {
                                        int dx = c - hero.x;
                                        int dy = r - hero.y;
                                        int absX = std::abs(dx);
                                        int absY = std::abs(dy);

                                        // A. ADJACENT CELL CLICK (Move)
                                        if (absX + absY == 1) {
                                            nextHeroPos = { c, r };
                                            moved = true;

                                            if (dx > 0)      SetPlayerAnimationState(PLAYER_ANIM_MOVE_RIGHT, 0.25f);
                                            else if (dx < 0) SetPlayerAnimationState(PLAYER_ANIM_MOVE_LEFT, 0.25f);
                                            else if (dy > 0) SetPlayerAnimationState(PLAYER_ANIM_MOVE_DOWN, 0.25f);
                                            else if (dy < 0) SetPlayerAnimationState(PLAYER_ANIM_MOVE_UP, 0.25f);
                                        }
                                        // B. DIAGONAL CELL CLICK (Throw Knife)
                                        else if (absX > 0 && absY > 0) {
                                            Position candidateDir = { (dx > 0) ? 1 : -1, (dy > 0) ? 1 : -1 };
                                            if (availableKnives > 0 && CanThrowKnifeInDir(hero, candidateDir)) {
                                                knifeDir = candidateDir;
                                                threwKnife = true;
                                            }
                                        }
                                        // C. STRAIGHT NON-ADJACENT CLICK (Dash)
                                        else if ((dx == 0 || dy == 0) && (absX + absY > 1)) {
                                            if (dashCharges > 0 && !IsShieldActive(shieldEndTime)) {
                                                nextHeroPos = { c, r };
                                                moved = true;
                                                isDash = true;

                                                if (dx > 0) {
                                                    g_Assets.playerDashSide.Reset();
                                                    SetPlayerAnimationState(PLAYER_ANIM_DASH_RIGHT, 0.35f);
                                                } else if (dx < 0) {
                                                    g_Assets.playerDashSide.Reset();
                                                    SetPlayerAnimationState(PLAYER_ANIM_DASH_LEFT, 0.35f);
                                                } else if (dy < 0) {
                                                    g_Assets.playerDashUp.Reset();
                                                    SetPlayerAnimationState(PLAYER_ANIM_DASH_UP, 0.35f);
                                                } else if (dy > 0) {
                                                    g_Assets.playerDashDown.Reset();
                                                    SetPlayerAnimationState(PLAYER_ANIM_DASH_DOWN, 0.35f);
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        } 

                        if (!showSettings && !isPaused && gameState == STATE_PLAYING) {
                            // Run timer countdown every frame
                            if (isStreakActive) {
                                streakTimeRemaining -= GetFrameTime();
                                if (streakTimeRemaining <= 0.0f) {
                                    isStreakActive = false;
                                    streakKills = 0;
                                    streakMultiplier = 1.0f;
                                    streakTimeRemaining = 0.0f;
                                }
                            }
                        }

                        //Knife trajectory
                        if (threwKnife) 
                        {
                            float throwDuration = 0.25f;
                            if (knifeDir.y < 0) {
                                g_Assets.playerThrowUp.Reset();
                                if (knifeDir.x > 0) SetPlayerAnimationState(PLAYER_ANIM_THROW_UP_RIGHT, throwDuration);
                                else                SetPlayerAnimationState(PLAYER_ANIM_THROW_UP_LEFT, throwDuration);
                            } else {
                                g_Assets.playerThrowDown.Reset();
                                if (knifeDir.x > 0) SetPlayerAnimationState(PLAYER_ANIM_THROW_DOWN_RIGHT, throwDuration);
                                else                SetPlayerAnimationState(PLAYER_ANIM_THROW_DOWN_LEFT, throwDuration);
                            }

                            availableKnives--;
                            Position currKnifePos = hero;
                            bool hasEmptyCandidate = false;
                            Position lastEmptyPos = currKnifePos;
                            bool hitCactus = false; // Reset per throw
                            bool hitEntity = false;
                            while (true) {
                                Position nextKnifePos = { currKnifePos.x + knifeDir.x, currKnifePos.y + knifeDir.y };

                                // Knife hits edge/wall (Miss)
                                if (nextKnifePos.x < 0 || nextKnifePos.x > 2 || nextKnifePos.y < 0 || nextKnifePos.y > 2) {
                                    break;
                                }

                                currKnifePos = nextKnifePos;

                                // 2. Check if knife hits a cactus
                                if (IsCactusAt(currKnifePos)) {
                                    gameCtx.consecutiveEmptyMoves = 0;
                                    bool hadKnife = HasDroppedKnifeAt(currKnifePos);
                                    // Knife travels along (knifeDir.x, knifeDir.y), so it impacts the cactus from (-knifeDir.x, -knifeDir.y)
                                    // Knife travels along (knifeDir.x, knifeDir.y), so it impacts from (-x, -y)
                                    CactusAnimState deathState = CACTUS_DEAD_KNIFE_DOWN_LEFT;
                                    if (knifeDir.x > 0 && knifeDir.y < 0)      deathState = CACTUS_DEAD_KNIFE_DOWN_LEFT;   // Threw Top-Right -> hit from Bottom-Left
                                    else if (knifeDir.x < 0 && knifeDir.y < 0) deathState = CACTUS_DEAD_KNIFE_DOWN_RIGHT;  // Threw Top-Left  -> hit from Bottom-Right
                                    else if (knifeDir.x < 0 && knifeDir.y > 0) deathState = CACTUS_DEAD_KNIFE_TOP_RIGHT;   // Threw Down-Left -> hit from Top-Left/Right side of GIF
                                    else                                       deathState = CACTUS_DEAD_KNIFE_TOP_LEFT;    // Threw Down-Right                              deathState = CACTUS_DEAD_KNIFE_DOWN_RIGHT;                                     deathState = CACTUS_DEAD_KNIFE_DOWN_RIGHT;

                                    SpawnDyingCactus(currKnifePos, deathState, hadKnife, 2.0f / 60.0f, CountDroppedKnivesAt(currKnifePos));
                                    cactuses.erase(std::remove(cactuses.begin(), cactuses.end(), currKnifePos), cactuses.end());

                                    
                                    streakKills++;
                                    gameCtx.totalCactiKilled++;
                                    if (currentGraceCharges < maxGraceCapacity) {
                                        currentGraceCharges++;
                                    }

                                    // Trigger or extend streak
                                    if (streakKills >= 3) {
                                        if (!isStreakActive) {
                                            isStreakActive = true;
                                            streakTimeRemaining = 4.0f;
                                        } else {
                                            streakTimeRemaining = std::min(streakTimeRemaining + 1.0f, 4.0f); // Capped at 4s max
                                        }
                                        streakMultiplier = 2.1f + (float)(streakKills - 3) * 0.1f;
                                    }

                                    int basePoints = 250;
                                    int earnedPoints = (int)(basePoints * streakMultiplier);
                                    score += earnedPoints;
                                    flowers += 1;
                                    totalFlowers += 1; 
                                    SaveStorageValue(STORAGE_POS_FLOWERS, totalFlowers);
                                    movesSinceLastCactusKill = 0;
                                    
                                    // Knife stops and rests on the cactus's actual tile
                                    TryDropKnifeAt(currKnifePos);
                                    hitCactus = true;
                                    hitEntity = true;
                                    break;
                                    }

                                // Check if knife hits a mushroom (plays knife-hit anim, does NOT kill it)
                                bool hitMushroom = false;
                                MushroomType hitMushType = MSH_HP;
                                for (const auto& m : mushrooms) {
                                    if (m.pos == currKnifePos) {
                                        hitMushroom = true;
                                        hitMushType = m.type;
                                        break;
                                    }
                                }

                                if (hitMushroom) {
                                    bool hadKnife = HasDroppedKnifeAt(currKnifePos);
                                    int knivesOnCell = CountDroppedKnivesAt(currKnifePos);

                                    CactusAnimState hitState = CACTUS_DEAD_KNIFE_DOWN_LEFT;
                                    if (knifeDir.x > 0 && knifeDir.y < 0)      hitState = CACTUS_DEAD_KNIFE_DOWN_LEFT;
                                    else if (knifeDir.x < 0 && knifeDir.y < 0) hitState = CACTUS_DEAD_KNIFE_DOWN_RIGHT;
                                    else if (knifeDir.x < 0 && knifeDir.y > 0) hitState = CACTUS_DEAD_KNIFE_TOP_RIGHT;
                                    else                                       hitState = CACTUS_DEAD_KNIFE_TOP_LEFT;

                                    SpawnDyingMushroom(currKnifePos, hitMushType, hitState, hadKnife, 2.0f / 60.0f, knivesOnCell);
                                    TryDropKnifeAt(currKnifePos);

                                    // Optional: if you want throwing at a mushroom to count as a hit instead of a miss:
                                    // hitCactus = true;
                                    hitEntity = true;
                                    break;
                                }

                                hasEmptyCandidate = true;
                                lastEmptyPos = currKnifePos;


                                
                                
                            }
                            if (hasEmptyCandidate && !hitEntity) {
                                int knivesBefore = CountDroppedKnivesAt(lastEmptyPos);
                                bool hadKnife = (knivesBefore > 0);

                                CactusAnimState hitState = CACTUS_DEAD_KNIFE_DOWN_LEFT;
                                if (knifeDir.x > 0 && knifeDir.y < 0)      hitState = CACTUS_DEAD_KNIFE_DOWN_LEFT;
                                else if (knifeDir.x < 0 && knifeDir.y < 0) hitState = CACTUS_DEAD_KNIFE_DOWN_RIGHT;
                                else if (knifeDir.x < 0 && knifeDir.y > 0) hitState = CACTUS_DEAD_KNIFE_TOP_RIGHT;
                                else                                       hitState = CACTUS_DEAD_KNIFE_TOP_LEFT;

                                knifeHitEffects.push_back({
                                    lastEmptyPos,
                                    hitState,
                                    hadKnife,
                                    0.35f,
                                    2.0f / 60.0f,
                                    0,
                                    0
                                });

                                TryDropKnifeAt(lastEmptyPos);
                            }
                            if (!hitEntity && !hasEmptyCandidate) {
                                availableKnives = std::min(availableKnives + 1, maxKnives);
                            }

                            if (!hitCactus)
                                {
                                    gameCtx.consecutiveEmptyMoves++;

                                    if (gameCtx.consecutiveEmptyMoves >= 3) {
                                    if (!IsShieldActive(shieldEndTime)) {
                                        hp--;
                                    }
                                    g_Assets.playerFall.Reset();
                                    SetPlayerAnimationState(PLAYER_ANIM_FALL, 0.50f);
                                    gameCtx.consecutiveEmptyMoves = 0;
                                    }
                                    
                                    // Non-killing move logic
                                    if (isStreakActive) {
                                        if (!IsShieldActive(shieldEndTime)) {
                                            currentGraceCharges--;
                                        }

                                        // If grace charges run out, streak ends cleanly
                                        if (currentGraceCharges < 0) {
                                            isStreakActive = false;
                                            streakKills = 0;
                                            streakMultiplier = 1.0f;
                                            currentGraceCharges = maxGraceCapacity; // Reset pool
                                        }

                                        
                                    } else {
                                        // Reset build-up counter if streak hasn't activated yet
                                        if (!IsShieldActive(shieldEndTime)) {
                                            streakKills = 0;
                                        }
                                    }
                                }
                        }


                        
 
                        if (isDash) 
                        {   
                            // 1. Consume dash charge
                            dashCharges--;

                            // 2. Calculate spatial bounds for the dash trajectory
                            int startX = std::min(hero.x, nextHeroPos.x);
                            int endX   = std::max(hero.x, nextHeroPos.x);
                            int startY = std::min(hero.y, nextHeroPos.y);
                            int endY   = std::max(hero.y, nextHeroPos.y);

                            // 3. Kill all cactuses encountered along the dash line
                            int killedCount = 0;
                            for (auto it = cactuses.begin(); it != cactuses.end(); ) {
                                if (it->x >= startX && it->x <= endX && it->y >= startY && it->y <= endY) {
                                    SpawnDyingCactus(*it, CACTUS_DEAD_NORMAL, HasDroppedKnifeAt(*it));
                                    it = cactuses.erase(it);
                                    killedCount++;
                                    gameCtx.totalCactiKilled++;
                                } else {
                                    ++it;
                                }
                            }

                            // 4. Pre-check if destination tile contains a mushroom
                            bool landedOnMushroom = false;
                            for (const auto& m : mushrooms) {
                                if (m.pos == nextHeroPos) {
                                    landedOnMushroom = true;
                                    break;
                                }
                            }

                            // Right above: else if (!landedOnMushroom)
                            if (landedOnMushroom) {
                                gameCtx.consecutiveEmptyMoves = 0; 
                            }

                            // 5. Evaluate Kill rewards OR Grace penalties
                            if (killedCount > 0) {
                                gameCtx.consecutiveEmptyMoves = 0;
                                streakKills += killedCount;
                                if (currentGraceCharges < maxGraceCapacity) {
                                    currentGraceCharges++;
                                }

                                if (streakKills >= 3) {
                                    if (!isStreakActive) {
                                        isStreakActive = true;
                                        streakTimeRemaining = 4.0f;
                                    } else {
                                        streakTimeRemaining = std::min(streakTimeRemaining + 1.0f, 4.0f); // Capped at 4s max
                                    }
                                    streakMultiplier = 2.1f + (float)(streakKills - 3) * 0.1f;
                                }

                                int basePoints = 250 * killedCount;
                                score += (int)(basePoints * streakMultiplier);
                                flowers += killedCount;
                                totalFlowers += killedCount;
                                SaveStorageValue(STORAGE_POS_FLOWERS, totalFlowers);
                                movesSinceLastCactusKill = 0;
                            } 
                            // ONLY deduct grace/reset streak if dash killed NOTHING AND did NOT land on a mushroom
                            else if (!landedOnMushroom) {

                                gameCtx.consecutiveEmptyMoves++;
                                if (gameCtx.consecutiveEmptyMoves >= 3) {
                                    if (!IsShieldActive(shieldEndTime)) {
                                        hp--;
                                    }
                                    g_Assets.playerFall.Reset();
                                    SetPlayerAnimationState(PLAYER_ANIM_FALL, 0.50f);
                                    gameCtx.consecutiveEmptyMoves = 0;
                                }
                                
                                if (isStreakActive) {
                                    if (!IsShieldActive(shieldEndTime)) {
                                        currentGraceCharges--;
                                    }

                                    if (currentGraceCharges < 0) {
                                        isStreakActive = false;
                                        streakKills = 0;
                                        streakMultiplier = 1.0f;
                                        currentGraceCharges = maxGraceCapacity;
                                    }

                                    
                                } else {
                                    if (!IsShieldActive(shieldEndTime)) {
                                        streakKills = 0;
                                    }
                                }
                            }

                            // 6. Update position
                            hero = nextHeroPos;

                            // 7. Collect dropped knives if ending on knife cell
                            for (auto it = droppedKnives.begin(); it != droppedKnives.end(); ) {
                                if (it->pos == hero && !IsCactusAt(hero)) {
                                    if (availableKnives < maxKnives) {
                                        availableKnives++;
                                    }
                                    it = droppedKnives.erase(it);
                                } else {
                                    ++it;
                                }
                            }

                            // 8. Process Mushroom Pickup Effects
                            for (auto it = mushrooms.begin(); it != mushrooms.end(); ) 
                            {
                                if (it->pos == hero) 
                                {
                                    if (it->type == MSH_HP) 
                                    {
                                        hp += GetMushroomHpBonus(playerUpgrades.hpMushroomLvl);
                                    }
                                    else if (it->type == MSH_SHIELD) 
                                    {
                                        shieldEndTime = (float)GetTime() + GetShieldDuration(playerUpgrades.shieldLvl);
                                    }
                                    else if (it->type == MSH_KILL_CACTUS) 
                                    {
                                        int killsToPerform = GetMushroomCactusKills(playerUpgrades.killMushroomLvl);
                                        int actualKills = 0;
                                        gameCtx.totalCactiKilled++;

                                        for (int k = 0; k < killsToPerform && !cactuses.empty(); k++) {
                                            int indexToKill = rand() % cactuses.size();
                                            Position killedPos = cactuses[indexToKill];
                                            SpawnDyingCactus(killedPos, CACTUS_DEAD_NORMAL, HasDroppedKnifeAt(killedPos));
                                            cactuses.erase(cactuses.begin() + indexToKill);
                                            actualKills++;
                                        }

                                        if (actualKills > 0) {
                                            streakKills += actualKills;
                                            if (currentGraceCharges < maxGraceCapacity) {
                                                currentGraceCharges++;
                                            }

                                            if (streakKills >= 3) {
                                                if (!isStreakActive) {
                                                    isStreakActive = true;
                                                    streakTimeRemaining = 4.0f;
                                                } else {
                                                    streakTimeRemaining = std::min(streakTimeRemaining + 1.0f, 4.0f); // Capped at 4s max
                                                }
                                                streakMultiplier = 2.1f + (float)(streakKills - 3) * 0.1f;
                                            }

                                            int basePoints = 250 * actualKills;
                                            score += (int)(basePoints * streakMultiplier);
                                            flowers += actualKills;
                                            totalFlowers += actualKills;
                                            SaveStorageValue(STORAGE_POS_FLOWERS, totalFlowers);
                                            movesSinceLastCactusKill = 0;
                                        }

                                        // --- DYNAMIC STAGE-AWARE INSTANT RESPAWN FIX ---
                                        int dummyCycle = 0;
                                        int targetCactuses = GetCactusAmount(gameCtx.totalCactiKilled, dummyCycle);

                                        // If board is empty AND target count for current stage is 1, spawn immediately regardless of cycle count
                                        if (cactuses.empty() && targetCactuses == 1) {
                                            SpawnCactusWithGrow(hero);
                                            pendingCactusRespawn = false;
                                            movesToCactusRespawn = 0;
                                        } else {
                                            // Multi-cactus stages keep the delayed timer
                                            pendingCactusRespawn = true; 
                                            movesToCactusRespawn = 2;
                                        }
                                    }

                                    it = mushrooms.erase(it);
                                } else {
                                    ++it;
                                }
                            }

                            // 9. Cactus proximity damage check (dash kill keeps dash animation priority)
                            if (IsNearToCactus(hero) && !IsShieldActive(shieldEndTime)) {
                                hp--;
                                if (hp > 0 && killedCount == 0) {
                                    g_Assets.playerTakeDamage.Reset();
                                    SetPlayerAnimationState(PLAYER_ANIM_TAKE_DAMAGE, 0.30f);
                                }
                            }

                            // 10. Spawn mushroom if eligible
                            if (score >= 15000 && mushrooms.empty()) {
                                int chance = GetMushroomSpawnChance(playerUpgrades.mushSpawnRateLvl);
                                if ((rand() % 100) < chance) {
                                    SpawnMushroomWithGrow(hero);
                                }
                            }
                        }
                        // IF MOVED
                        else if (moved)
                        {   
                            bool didAttack = false;

                            // Restore dash charge
                            if (dashCharges < MAX_DASH_CHARGES) {
                                dashCharges++;
                            }

                            // Check what is on the target tile
                            bool hitCactus = IsCactusAt(nextHeroPos);
                            
                            // Check if hero is moving onto a mushroom
                            bool hitMushroom = false;
                            for (const auto& m : mushrooms) {
                                if (m.pos == nextHeroPos) {
                                    hitMushroom = true;
                                    break;
                                }
                            }

                            // Right above: else if (!landedOnMushroom)
                            if (hitMushroom) {
                                gameCtx.consecutiveEmptyMoves = 0; 
                            }

                            if (hitCactus)
                            {
                                didAttack = true;

                                int attackDx = nextHeroPos.x - hero.x;
                                int attackDy = nextHeroPos.y - hero.y;
                                float attackDuration = 0.25f;

                                if (attackDx > 0) {
                                    g_Assets.playerAttackSide.Reset();
                                    SetPlayerAnimationState(PLAYER_ANIM_ATTACK_RIGHT, attackDuration);
                                } else if (attackDx < 0) {
                                    g_Assets.playerAttackSide.Reset();
                                    SetPlayerAnimationState(PLAYER_ANIM_ATTACK_LEFT, attackDuration);
                                } else if (attackDy < 0) {
                                    g_Assets.playerAttackUp.Reset();
                                    SetPlayerAnimationState(PLAYER_ANIM_ATTACK_UP, attackDuration);
                                } else if (attackDy > 0) {
                                    g_Assets.playerAttackDown.Reset();
                                    SetPlayerAnimationState(PLAYER_ANIM_ATTACK_DOWN, attackDuration);
                                }

                                gameCtx.consecutiveEmptyMoves = 0;
                                SpawnDyingCactus(nextHeroPos, CACTUS_DEAD_NORMAL, HasDroppedKnifeAt(nextHeroPos));
                                cactuses.erase(std::remove(cactuses.begin(), cactuses.end(), nextHeroPos), cactuses.end()); 
                                
                                streakKills++;
                                gameCtx.totalCactiKilled++;
                                if (currentGraceCharges < maxGraceCapacity) {
                                    currentGraceCharges++;
                                }

                                if (streakKills >= 3) {
                                    if (!isStreakActive) {
                                        isStreakActive = true;
                                        streakTimeRemaining = 4.0f;
                                    } else {
                                        streakTimeRemaining = std::min(streakTimeRemaining + 1.0f, 4.0f); // Capped at 4s max
                                    }
                                    streakMultiplier = 2.1f + (float)(streakKills - 3) * 0.1f;
                                }

                                int basePoints = 250;
                                int earnedPoints = (int)(basePoints * streakMultiplier);
                                score += earnedPoints;
                                flowers += 1;
                                totalFlowers += 1;
                                SaveStorageValue(STORAGE_POS_FLOWERS, totalFlowers);
                                movesSinceLastCactusKill = 0;
                            }
                            else 
                            {
                                movesSinceLastCactusKill++;

                                if (!hitMushroom) {
                                    gameCtx.consecutiveEmptyMoves++;
                                    if (gameCtx.consecutiveEmptyMoves >= 3) {
                                        if (!IsShieldActive(shieldEndTime)) {
                                            hp--;
                                        }
                                        g_Assets.playerFall.Reset();
                                        SetPlayerAnimationState(PLAYER_ANIM_FALL, 0.50f);
                                        gameCtx.consecutiveEmptyMoves = 0;
                                    }
                                }

                                // Apply grace penalty ONLY IF the move did NOT hit a cactus AND did NOT land on a mushroom
                                if (!hitMushroom) 
                                {
                                    if (isStreakActive) 
                                    {
                                        if (!IsShieldActive(shieldEndTime)) {
                                            currentGraceCharges--;
                                        }

                                        if (currentGraceCharges < 0) {
                                            isStreakActive = false;
                                            streakKills = 0;
                                            streakMultiplier = 1.0f;
                                            currentGraceCharges = maxGraceCapacity;
                                        }

                                        
                                    } 
                                    else 
                                    {
                                        if (!IsShieldActive(shieldEndTime)) {
                                            streakKills = 0;
                                        }
                                    }
                                }
                                else 
                                {
                                    //empty step logic
                                    movesSinceLastCactusKill++;
                                    
                                }
                            }


                                hero = nextHeroPos;


                            // Collect dropped knives
                            for (auto it = droppedKnives.begin(); it != droppedKnives.end(); ) {
                                if (it->pos == hero && !IsCactusAt(hero)) {
                                    if (availableKnives < maxKnives) {
                                        availableKnives++;
                                    }
                                    it = droppedKnives.erase(it);
                                } else {
                                    ++it;
                                }
                            }

                            // Process Mushroom Pickup
                            for (auto it = mushrooms.begin(); it != mushrooms.end(); ) 
                            {
                                if (it->pos == hero) 
                                {
                                    if (it->type == MSH_HP) 
                                    {
                                        hp += GetMushroomHpBonus(playerUpgrades.hpMushroomLvl);
                                    }
                                    else if (it->type == MSH_SHIELD) 
                                    {
                                        shieldEndTime = (float)GetTime() + GetShieldDuration(playerUpgrades.shieldLvl);
                                    }
                                    else if (it->type == MSH_KILL_CACTUS) 
                                    {
                                        int killsToPerform = GetMushroomCactusKills(playerUpgrades.killMushroomLvl);
                                        int actualKills = 0;
                                        gameCtx.totalCactiKilled++;

                                        for (int k = 0; k < killsToPerform && !cactuses.empty(); k++) {
                                            int indexToKill = rand() % cactuses.size();
                                            Position killedPos = cactuses[indexToKill];
                                            SpawnDyingCactus(killedPos, CACTUS_DEAD_NORMAL, HasDroppedKnifeAt(killedPos));
                                            cactuses.erase(cactuses.begin() + indexToKill);
                                            actualKills++;
                                        }

                                        if (actualKills > 0) {
                                            streakKills += actualKills;
                                            if (currentGraceCharges < maxGraceCapacity) {
                                                currentGraceCharges++;
                                            }

                                            if (streakKills >= 3) {
                                                if (!isStreakActive) {
                                                    isStreakActive = true;
                                                    streakTimeRemaining = 4.0f;
                                                } else {
                                                    streakTimeRemaining = std::min(streakTimeRemaining + 1.0f, 4.0f); // Capped at 4s max
                                                }
                                                streakMultiplier = 3.1f + (float)(streakKills - 3) * 0.1f;
                                            }

                                            int basePoints = 250 * actualKills;
                                            score += (int)(basePoints * streakMultiplier);
                                            flowers += actualKills;
                                            totalFlowers += actualKills;
                                            SaveStorageValue(STORAGE_POS_FLOWERS, totalFlowers);
                                            movesSinceLastCactusKill = 0;
                                        }

                                        // DYNAMIC STAGE-AWARE INSTANT RESPAWN FIX 
                                        int dummyCycle = 0;
                                        int targetCactuses = GetCactusAmount(gameCtx.totalCactiKilled, dummyCycle);

                                        // If board is empty AND target count for current stage is 1, spawn immediately regardless of cycle count
                                        if (cactuses.empty() && targetCactuses == 1) {
                                            SpawnCactusWithGrow(hero);
                                            pendingCactusRespawn = false;
                                            movesToCactusRespawn = 0;
                                        } else {
                                            // Multi-cactus stages keep the delayed timer
                                            pendingCactusRespawn = true; 
                                            movesToCactusRespawn = 2;
                                        }
                                    }

                                    it = mushrooms.erase(it);
                                } else {
                                    ++it;
                                }
                            }

                            // Damage check (attack animation takes priority over take-damage animation)
                            if (IsNearToCactus(hero) && !IsShieldActive(shieldEndTime)) {
                                hp--;
                                if (hp > 0 && !didAttack) {
                                    g_Assets.playerTakeDamage.Reset();
                                    SetPlayerAnimationState(PLAYER_ANIM_TAKE_DAMAGE, 0.30f);
                                }
                            }

                            // Mushroom spawn attempt
                            bool canSpawnMushroom = (movesSinceLastCactusKill < 3);
                            if (canSpawnMushroom && score >= 15000 && mushrooms.empty()) {
                                int chance = GetMushroomSpawnChance(playerUpgrades.mushSpawnRateLvl);
                                if ((rand() % 100) < chance) {
                                    SpawnMushroomWithGrow(hero);
                                }
                            }
                        }

                            //Respawn cactus if destroed by mushroom
                        if (moved || isDash) 
                        {
                        
                            if (pendingCactusRespawn) 
                            {
                                movesToCactusRespawn--; // Count down 1 move
                    
                                // When 2 moves have passed, trigger the spawn and turn off flag
                                if (movesToCactusRespawn <= 0) 
                                {
                                    SpawnCactusWithGrow(hero);
                                    pendingCactusRespawn = false;
                                }
                            }
                        }

                        


                            //convert flowers to hp
                        if(flowers >= 3)
                        {
                            hp++;
                            score = score + 200;
                            flowers = flowers - 3;
                        }

                            //updates highest score
                        if (score > highestScore) {
                            highestScore = score;
                            SaveGameData(highestScore, playerUpgrades); 
                        }
                    
                            //Calculates how many cactuses should be on screen
                        // Replaces previous GetCactusAmount call in SCENE_GAME:
                        int targetCactuses = GetCactusAmount(gameCtx.totalCactiKilled, gameCtx.cycleCount);


                        // Hold off spawning extra cactuses while waiting for the timer
                        if (pendingCactusRespawn) {
                            targetCactuses--;
                        }

                        

                        // Fill up to the target amount
                        while ((int)cactuses.size() < targetCactuses) 
                        {
                            SpawnCactusWithGrow(hero);
                        }

                            // end the game
                        // Start 2-second death sequence instead of immediate Game Over
                        if (hp <= 0 && !isDying) 
                        {
                            hp = 0;
                            isDying = true;
                            deathScreenTimer = deathScreenDelay;
                            g_Assets.playerDeath.Reset();
                            g_Assets.currentHeroState = PLAYER_ANIM_DEAD;
                        }
                    

                    }
                    // 2-second death delay before showing Game Over screen
                    if (isDying) {
                        deathScreenTimer -= dt;
                        if (deathScreenTimer <= 0.0f) {
                            deathScreenTimer = 0.0f;
                            isDying = false;
                            gameState = STATE_GAME_OVER;
                        }
                    }
                    else if (gameState == STATE_GAME_OVER) {
                        bool mouseRestartClicked = CheckCollisionPointRec(mousePoint, restartBtn) && 
                                                (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsMouseButtonReleased(MOUSE_BUTTON_LEFT));
                        bool keyRestartPressed = IsKeyPressed(KEY_ENTER);

                        bool mouseExitClicked = CheckCollisionPointRec(mousePoint, exitGameBtn) && 
                                                (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsMouseButtonReleased(MOUSE_BUTTON_LEFT));

                        if (mouseRestartClicked || keyRestartPressed) {
                            // Resetting on menu play or game restart
                            ResetGame(gameCtx, playerUpgrades);
                            SyncVarsFromContext();
                            isDying = false;
                            deathScreenTimer = 0.0f;
                            g_Assets.playerDeath.Reset();
                            g_Assets.currentHeroState = PLAYER_ANIM_IDLE;
                            currentVisualPos = GridToCenter(hero.x, hero.y);
                        }
                        else if (mouseExitClicked) {
                            isDying = false;
                            deathScreenTimer = 0.0f;
                            g_Assets.playerDeath.Reset();
                            g_Assets.currentHeroState = PLAYER_ANIM_IDLE;
                            currentScene = SCENE_MAIN_MENU;
                            g_Assets.menuLogoAnim.Reset();
                            logoIsFrozen = false;
                            logoFreezeTimer = 0.0f;
                        }
                    }

                    
                }
                SyncContextFromVars();
                break;
            }
        } // End of switch(currentScene)

// LAMBDA FOR RENDER
        auto DrawGameScene = [&]() {

            auto DrawTextOutlined = [&](const char* text, Vector2 pos, float fontSize, float spacing, Color textColor, Color outlineColor = BLACK, float thickness = 1.0f) {
                // 4-way cross (crispest for small pixel fonts)
                DrawTextEx(g_Assets.mainFont, text, Vector2{ pos.x - thickness, pos.y }, fontSize, spacing, outlineColor);
                DrawTextEx(g_Assets.mainFont, text, Vector2{ pos.x + thickness, pos.y }, fontSize, spacing, outlineColor);
                DrawTextEx(g_Assets.mainFont, text, Vector2{ pos.x, pos.y - thickness }, fontSize, spacing, outlineColor);
                DrawTextEx(g_Assets.mainFont, text, Vector2{ pos.x, pos.y + thickness }, fontSize, spacing, outlineColor);


                 DrawTextEx(g_Assets.mainFont, text, Vector2{ pos.x - thickness, pos.y - thickness }, fontSize, spacing, outlineColor);
                 DrawTextEx(g_Assets.mainFont, text, Vector2{ pos.x + thickness, pos.y - thickness }, fontSize, spacing, outlineColor);
                 DrawTextEx(g_Assets.mainFont, text, Vector2{ pos.x - thickness, pos.y + thickness }, fontSize, spacing, outlineColor);
                 DrawTextEx(g_Assets.mainFont, text, Vector2{ pos.x + thickness, pos.y + thickness }, fontSize, spacing, outlineColor);

                // Foreground text
                DrawTextEx(g_Assets.mainFont, text, pos, fontSize, spacing, textColor);
            };

            
            const float hiScoreFontSize = 15.0f; 
            const Vector2 hiScorePos    = { 50.0f, 42.0f };

            const float scoreFontSize   = 15.0f; 
            const Vector2 scorePos      = { 50.0f, 68.0f }; 

            const float hpFontSize      = 15.0f; 
            const Vector2 hpPos         = { 70.0f, 99.0f };

            const float streakFontSize  = 13.0f; 
            const float streakY         = 129.0f;
            const float streakBarHeight = 2.0f;
            const float streakBarGap    = 2.0f;  
            const float graceFontSize   = 12.0f; 
            const float graceGap        = 6.0f;  

            // HUD Top Bar
            DrawTextOutlined(TextFormat("%d", highestScore), hiScorePos, hiScoreFontSize, 1.0f, BLACK, GOLD);
            DrawTextEx(g_Assets.mainFont, TextFormat("%d", score), scorePos, scoreFontSize, 1.0f, BLACK);
            DrawTextEx(g_Assets.mainFont, TextFormat("%d", hp), hpPos, hpFontSize, 1.0f, RED);

            // Dash Bar Indicator (above 3x3 grid; tune dashX / dashY / dashWidth to fit)
            int clampedDash = std::clamp(dashCharges, 0, 3);
            Texture2D dashTex = g_Assets.dashBarTextures[clampedDash];

            float dashX = 191.0f;      // <-- change this to move left/right
            float dashY = 80.0f;     // <-- change this to move up/down
            float dashWidth = 132.0f; // <-- change this to scale size

            if (dashTex.id > 0 && dashTex.width > 0 && dashTex.height > 0) {
                float aspect = (float)dashTex.height / (float)dashTex.width;
                Rectangle dashSrc = { 0.0f, 0.0f, (float)dashTex.width, (float)dashTex.height };
                Rectangle dashDst = { dashX, dashY, dashWidth, dashWidth * aspect };
                DrawTexturePro(dashTex, dashSrc, dashDst, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
            } else {
                DrawTextEx(g_Assets.mainFont, "DASH:", Vector2{ dashX, dashY + 4.0f }, 12.0f, 1.0f, DARKBLUE);
                for (int i = 0; i < MAX_DASH_CHARGES; i++) {
                    Color dashColor = (i < clampedDash) ? BLUE : DARKGRAY;
                    DrawRectangle((int)(dashX + 45.0f + i * 16), (int)(dashY + 6.0f), 12, 9, dashColor);
                    DrawRectangleLines((int)(dashX + 45.0f + i * 16), (int)(dashY + 6.0f), 12, 9, WHITE);
                }
            }
            
            // Knives Counter
            DrawTextEx(g_Assets.mainFont, TextFormat("%d/%d", availableKnives, maxKnives), Vector2{ 140.0f, 100.0f }, 12.0f, 1.0f, BROWN);


            // Flowers Bar Indicator 
            int clampedFlowers = std::clamp(flowers, 0, 3);
            Texture2D flowerTex = g_Assets.flowerBarTextures[clampedFlowers];

            float flowerX = 196.0f;     // <-- move left/right
            float flowerY = 30.0f;     // <-- move up/down
            float flowerWidth = 128.0f; // <-- scale size

            if (flowerTex.id > 0 && flowerTex.width > 0 && flowerTex.height > 0) {
                float aspect = (float)flowerTex.height / (float)flowerTex.width;
                Rectangle flowerSrc = { 0.0f, 0.0f, (float)flowerTex.width, (float)flowerTex.height };
                Rectangle flowerDst = { flowerX, flowerY, flowerWidth, flowerWidth * aspect };
                DrawTexturePro(flowerTex, flowerSrc, flowerDst, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
            } else {
                DrawTextEx(g_Assets.mainFont, "FLOWERS", Vector2{ flowerX, flowerY - 14.0f }, 12.0f, 1.0f, DARKGREEN);
                for (int i = 0; i < 3; i++) {
                    int slotX = (int)(flowerX + 12.0f + i * 28.0f);
                    int slotY = (int)(flowerY + 12.0f);
                    Color flowerColor = (i < clampedFlowers) ? PINK : DARKGRAY;
                    DrawCircle(slotX, slotY, 8, flowerColor);
                    DrawCircleLines(slotX, slotY, 9, WHITE);
                }
            }

            

            // Helper to draw a static PNG centered on a tile
            auto DrawCenteredTexture = [](Texture2D tex, Vector2 centerPos, float targetWidth) {
                float w = targetWidth;
                float h = w * ((float)tex.height / (float)tex.width);
                Rectangle src = { 0.0f, 0.0f, (float)tex.width, (float)tex.height };
                Rectangle dst = { centerPos.x - w * 0.5f, centerPos.y - h * 0.5f, w, h };
                DrawTexturePro(tex, src, dst, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
            };

            auto DrawEntityShadow = [&](Vector2 centerPos, float targetWidth = 72.0f, float yOffset = 18.0f, float xOffset = 0.0f) {
                if (g_Assets.entityShadow.id > 0) {
                    DrawCenteredTexture(
                        g_Assets.entityShadow,
                        Vector2{ centerPos.x + xOffset, centerPos.y + yOffset },
                        targetWidth
                    );
                }
            };

            // Helper to pick an AnimatedSprite with safe fallback to a static PNG
            auto DrawCactusSpriteOrFallback = [&](AnimatedSprite& anim, Texture2D fallbackTex, Vector2 centerPos, float targetWidth) {
                if (anim.texture.id > 0) {
                    anim.Draw(centerPos, targetWidth);
                } else if (fallbackTex.id > 0) {
                    DrawCenteredTexture(fallbackTex, centerPos, targetWidth);
                } else {
                    DrawRectangle((int)(centerPos.x - 35.0f), (int)(centerPos.y - 40.0f), 70, 80, DARKGREEN);
                }
            };

            // Cacti Entities
            
            for (const auto& cactus : cactuses) {
                Vector2 visualCactusPos = GridToCenter(cactus.x, cactus.y);
                DrawEntityShadow(visualCactusPos, 72.0f, 6.0f);

                const int knifeCount = CountDroppedKnivesAt({ cactus.x, cactus.y });

                const GrowingCactus* activeGrow = nullptr;
                for (const auto& gc : growingCactuses) {
                    if (gc.pos.x == cactus.x && gc.pos.y == cactus.y) {
                        activeGrow = &gc;
                        break;
                    }
                }

                if (activeGrow != nullptr) {
                    AnimatedSprite* sprite = &g_Assets.cactusGrow;
                    if (knifeCount >= 2 && g_Assets.cactusGrowTwoKnives.texture.id > 0) {
                        sprite = &g_Assets.cactusGrowTwoKnives;
                    } else if (knifeCount == 1 && g_Assets.cactusGrowOneKnife.texture.id > 0) {
                        sprite = &g_Assets.cactusGrowOneKnife;
                    }
                    if (sprite->bakedFrames && !sprite->frameTextures.empty()) {
                        sprite->DrawFrame(visualCactusPos, 72.0f, activeGrow->currentFrame);
                        continue;
                    }
                    if (sprite->texture.id > 0) {
                        sprite->Draw(visualCactusPos, 72.0f);
                        continue;
                    }

                }

                if (knifeCount >= 2 && g_Assets.cactusIdleTwoKnives.id > 0) {
                    DrawCenteredTexture(g_Assets.cactusIdleTwoKnives, visualCactusPos, 72.0f);
                } else if (knifeCount == 1 && g_Assets.cactusIdleKnife.id > 0) {
                    DrawCenteredTexture(g_Assets.cactusIdleKnife, visualCactusPos, 72.0f);
                } else if (g_Assets.cactusIdle.id > 0) {
                    DrawCenteredTexture(g_Assets.cactusIdle, visualCactusPos, 72.0f);
                } else {
                    DrawRectangle((int)(visualCactusPos.x - 35.0f), (int)(visualCactusPos.y - 40.0f), 70, 80, DARKGREEN);
                }
            }

            

            // Dying Cacti View Models (visual only — already dead mechanically)
            for (const auto& dc : dyingCactuses) {
                Vector2 visualPos = GridToCenter(dc.pos.x, dc.pos.y);

                DrawEntityShadow(visualPos, 72.0f, 6.0f);
                

                if (dc.startDelay > 0.0f) {
                    if (dc.knifeCount >= 2 && g_Assets.cactusIdleTwoKnives.id > 0) {
                        DrawCenteredTexture(g_Assets.cactusIdleTwoKnives, visualPos, 72.0f);
                    } else if (dc.knifeCount == 1 && g_Assets.cactusIdleKnife.id > 0) {
                        DrawCenteredTexture(g_Assets.cactusIdleKnife, visualPos, 72.0f);
                    } else if (g_Assets.cactusIdle.id > 0) {
                        DrawCenteredTexture(g_Assets.cactusIdle, visualPos, 72.0f);
                    }
                    continue;
                }

                switch (dc.state) {
                    case CACTUS_DEAD_NORMAL:
                        if (dc.hasKnife && g_Assets.cactusDeathKnife.texture.id > 0)
                            g_Assets.cactusDeathKnife.Draw(visualPos, 72.0f);
                        else
                            DrawCactusSpriteOrFallback(g_Assets.cactusDeath, g_Assets.cactusIdle, visualPos, 72.0f);
                        break;
                    case CACTUS_DEAD_KNIFE_TOP_RIGHT:
                        if (dc.hasKnife && g_Assets.cactusDeadKnifeTopRightOnKnife.texture.id > 0)
                            g_Assets.cactusDeadKnifeTopRightOnKnife.Draw(visualPos, 72.0f);
                        else
                            DrawCactusSpriteOrFallback(g_Assets.cactusDeadKnifeTopRight, g_Assets.cactusIdle, visualPos, 72.0f);
                        break;
                    case CACTUS_DEAD_KNIFE_TOP_LEFT:
                        if (dc.hasKnife && g_Assets.cactusDeadKnifeTopLeftOnKnife.texture.id > 0)
                            g_Assets.cactusDeadKnifeTopLeftOnKnife.Draw(visualPos, 72.0f);
                        else
                            DrawCactusSpriteOrFallback(g_Assets.cactusDeadKnifeTopLeft, g_Assets.cactusIdle, visualPos, 72.0f);
                        break;
                    case CACTUS_DEAD_KNIFE_DOWN_LEFT:
                        if (dc.hasKnife && g_Assets.cactusDeadKnifeDownLeftOnKnife.texture.id > 0)
                            g_Assets.cactusDeadKnifeDownLeftOnKnife.Draw(visualPos, 72.0f);
                        else
                            DrawCactusSpriteOrFallback(g_Assets.cactusDeadKnifeDownLeft, g_Assets.cactusIdle, visualPos, 72.0f);
                        break;
                    case CACTUS_DEAD_KNIFE_DOWN_RIGHT:
                        if (dc.hasKnife && g_Assets.cactusDeadKnifeDownRightOnKnife.texture.id > 0)
                            g_Assets.cactusDeadKnifeDownRightOnKnife.Draw(visualPos, 72.0f);
                        else
                            DrawCactusSpriteOrFallback(g_Assets.cactusDeadKnifeDownRight, g_Assets.cactusIdle, visualPos, 72.0f);
                        break;
                    default:
                        break;
                }
            }

               

            // Dropped Knives on Empty Cells (1 or 2 PNGs)
            for (int y = 0; y < 3; y++) {
                for (int x = 0; x < 3; x++) {
                    Position cellPos = { x, y };
                    if (IsCactusAt(cellPos)) continue;

                    bool hasMushroom = false;
                    for (const auto& m : mushrooms) {
                        if (m.pos == cellPos) {
                            hasMushroom = true;
                            break;
                        }
                    }
                    if (hasMushroom) continue;

                    int count = CountDroppedKnivesAt(cellPos);
                    if (count <= 0) continue;

                    Vector2 visualCellPos = GridToCenter(x, y);

                    if (count >= 2 && g_Assets.knifeCellVisuals.twoKnivesTex.id > 0) {
                        DrawCenteredTexture(g_Assets.knifeCellVisuals.twoKnivesTex, visualCellPos, 72.0f);
                    } else if (g_Assets.knifeCellVisuals.oneKnifeTex.id > 0) {
                        DrawCenteredTexture(g_Assets.knifeCellVisuals.oneKnifeTex, visualCellPos, 72.0f);
                    }
                }
            }

            // Empty-cell Knife Hit Overlays
            for (const auto& kh : knifeHitEffects) {
                if (kh.startDelay > 0.0f) continue;

                Vector2 visualPos = GridToCenter(kh.pos.x, kh.pos.y);


                // In Step 5 (update loop) and Step 6 (DrawGameScene)
                auto& kv = g_Assets.knifeCellVisuals;
                AnimatedSprite* sprite = nullptr;
                switch (kh.state) {
                    case CACTUS_DEAD_KNIFE_TOP_RIGHT:
                        sprite = kh.hadKnife ? &kv.hitTopRightOnKnife : &kv.hitTopRight;
                        break;
                    case CACTUS_DEAD_KNIFE_TOP_LEFT:
                        sprite = kh.hadKnife ? &kv.hitTopLeftOnKnife : &kv.hitTopLeft;
                        break;
                    case CACTUS_DEAD_KNIFE_DOWN_LEFT:
                        sprite = kh.hadKnife ? &kv.hitDownLeftOnKnife : &kv.hitDownLeft;
                        break;
                    case CACTUS_DEAD_KNIFE_DOWN_RIGHT:
                    default:
                        sprite = kh.hadKnife ? &kv.hitDownRightOnKnife : &kv.hitDownRight;
                        break;
                }

                if (sprite != nullptr) {
                    if (sprite->bakedFrames && !sprite->frameTextures.empty()) {
                        sprite->DrawFrame(visualPos, 72.0f, kh.currentFrame);
                    } else if (sprite->texture.id > 0) {
                        sprite->Draw(visualPos, 72.0f);
                    }
                }
            }

            // HERO
            Vector2 visualHeroPos = currentVisualPos;

            DrawEntityShadow(visualHeroPos, 72.0f, 4.0f, -4.0f);

            // Draw Animated Hero
            switch (g_Assets.currentHeroState) {
                case PLAYER_ANIM_MOVE_RIGHT:
                    g_Assets.playerMoveRight.Draw(visualHeroPos, 72.0f);
                    break;
                case PLAYER_ANIM_MOVE_LEFT:
                    g_Assets.playerMoveRight.Draw(visualHeroPos, 72.0f, WHITE, true);
                    break;
                case PLAYER_ANIM_MOVE_UP:
                    g_Assets.playerMoveUp.Draw(visualHeroPos, 72.0f);
                    break;
                case PLAYER_ANIM_MOVE_DOWN:
                    g_Assets.playerMoveDown.Draw(visualHeroPos, 72.0f);
                    break;
                case PLAYER_ANIM_ATTACK_RIGHT:
                    g_Assets.playerAttackSide.Draw(visualHeroPos, 72.0f);
                    break;
                case PLAYER_ANIM_ATTACK_LEFT:
                    g_Assets.playerAttackSide.Draw(visualHeroPos, 72.0f, WHITE, true);
                    break;
                case PLAYER_ANIM_ATTACK_UP:
                    g_Assets.playerAttackUp.Draw(visualHeroPos, 72.0f);
                    break;
                case PLAYER_ANIM_ATTACK_DOWN:
                    g_Assets.playerAttackDown.Draw(visualHeroPos, 72.0f);
                    break;
                case PLAYER_ANIM_DASH_RIGHT:
                    g_Assets.playerDashSide.Draw(visualHeroPos, 72.0f);
                    break;
                case PLAYER_ANIM_DASH_LEFT:
                    g_Assets.playerDashSide.Draw(visualHeroPos, 72.0f, WHITE, true);
                    break;
                case PLAYER_ANIM_DASH_UP:
                    g_Assets.playerDashUp.Draw(visualHeroPos, 72.0f);
                    break;
                case PLAYER_ANIM_DASH_DOWN:
                    g_Assets.playerDashDown.Draw(visualHeroPos, 72.0f);
                    break;
                case PLAYER_ANIM_THROW_UP_RIGHT:
                    g_Assets.playerThrowUp.Draw(visualHeroPos, 72.0f);
                    break;
                case PLAYER_ANIM_THROW_UP_LEFT:
                    g_Assets.playerThrowUp.Draw(visualHeroPos, 72.0f, WHITE, true);
                    break;
                case PLAYER_ANIM_THROW_DOWN_RIGHT:
                    g_Assets.playerThrowDown.Draw(visualHeroPos, 72.0f);
                    break;
                case PLAYER_ANIM_THROW_DOWN_LEFT:
                    g_Assets.playerThrowDown.Draw(visualHeroPos, 72.0f, WHITE, true);
                    break;
                case PLAYER_ANIM_DEAD:
                    if (!isDying && gameState == STATE_PLAYING) {
                        g_Assets.playerIdle.Draw(visualHeroPos, 72.0f);
                    } else if (!g_Assets.playerDeath.isFinished) {
                        g_Assets.playerDeath.Draw(visualHeroPos, 72.0f);
                    } else if (g_Assets.playerDeadTex.id > 0) {
                        float deadW = 72.0f;
                        float deadH = deadW * ((float)g_Assets.playerDeadTex.height / (float)g_Assets.playerDeadTex.width);
                        Rectangle deadSrc = { 0.0f, 0.0f, (float)g_Assets.playerDeadTex.width, (float)g_Assets.playerDeadTex.height };
                        Rectangle deadDst = { visualHeroPos.x - deadW * 0.5f, visualHeroPos.y - deadH * 0.5f, deadW, deadH };
                        DrawTexturePro(g_Assets.playerDeadTex, deadSrc, deadDst, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
                    } else {
                        g_Assets.playerDeath.Draw(visualHeroPos, 72.0f);
                    }
                    break;
                case PLAYER_ANIM_FALL:
                    g_Assets.playerFall.Draw(visualHeroPos, 72.0f);
                    break;
                case PLAYER_ANIM_TAKE_DAMAGE:
                    g_Assets.playerTakeDamage.Draw(visualHeroPos, 72.0f);
                    break;
                default:
                    g_Assets.playerIdle.Draw(visualHeroPos, 72.0f);
                    break;
            }

            // Draw Shield GIF attached to smooth visual position (same anchor as hero & shadow)
            if (IsShieldActive(shieldEndTime)) {
                Vector2 shieldPos = { visualHeroPos.x, visualHeroPos.y }; // tweak offsets if needed
                float shieldWidth = 72.0f;

                if (g_Assets.shieldAnim.bakedFrames && !g_Assets.shieldAnim.frameTextures.empty()) {
                    int idx = std::clamp(
                        g_Assets.shieldAnim.currentFrame,
                        0,
                        (int)g_Assets.shieldAnim.frameTextures.size() - 1
                    );
                    Texture2D frameTex = g_Assets.shieldAnim.frameTextures[(size_t)idx];
                    if (frameTex.id > 0 && frameTex.width > 0 && frameTex.height > 0) {
                        float h = shieldWidth * ((float)frameTex.height / (float)frameTex.width);
                        Rectangle src = { 0.0f, 0.0f, (float)frameTex.width, (float)frameTex.height };
                        Rectangle dst = { shieldPos.x - shieldWidth * 0.5f, shieldPos.y - h * 0.5f, shieldWidth, h };
                        DrawTexturePro(frameTex, src, dst, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
                    }
                } else if (g_Assets.shieldAnim.texture.id > 0) {
                    g_Assets.shieldAnim.Draw(shieldPos, shieldWidth);
                } else {
                    // Fallback if the GIF isn't loaded
                    DrawCircleLines((int)shieldPos.x, (int)shieldPos.y, 28, SKYBLUE);
                }
            }

            // Mushroom Entities
            for (const auto& m : mushrooms) {
                Vector2 visualMushPos = GridToCenter(m.pos.x, m.pos.y);

                DrawEntityShadow(visualMushPos, 48.0f, 4.0f, 0.0f);

                MushroomVisualSet& set = GetMushroomVisualSet(m.type);
                const int knifeCount = CountDroppedKnivesAt(m.pos);

                bool isGrowing = false;
                for (const auto& gm : growingMushrooms) {
                    if (gm.pos.x == m.pos.x && gm.pos.y == m.pos.y) {
                        isGrowing = true;
                        break;
                    }
                }

                if (isGrowing) {
                    if (knifeCount >= 2 && set.growTwoKnives.texture.id > 0) {
                        set.growTwoKnives.Draw(visualMushPos, 72.0f);
                        continue;
                    } else if (knifeCount == 1 && set.growOneKnife.texture.id > 0) {
                        set.growOneKnife.Draw(visualMushPos, 72.0f);
                        continue;
                    } else if (set.grow.texture.id > 0) {
                        set.grow.Draw(visualMushPos, 72.0f);
                        continue;
                    }
                }

                bool hasActiveKnifeOverlay = false;
                for (const auto& dm : dyingMushrooms) {
                    if (dm.pos.x == m.pos.x && dm.pos.y == m.pos.y && dm.startDelay <= 0.0f) {
                        MushroomVisualSet& mset = GetMushroomVisualSet(m.type);
                        bool hasAnim =
                            (dm.state == CACTUS_DEAD_NORMAL && ((dm.hasKnife && mset.deathKnife.texture.id > 0) || mset.death.texture.id > 0)) ||
                            (dm.state == CACTUS_DEAD_KNIFE_TOP_RIGHT && ((dm.hasKnife && mset.deadTopRightOnKnife.texture.id > 0) || mset.deadTopRight.texture.id > 0)) ||
                            (dm.state == CACTUS_DEAD_KNIFE_TOP_LEFT && ((dm.hasKnife && mset.deadTopLeftOnKnife.texture.id > 0) || mset.deadTopLeft.texture.id > 0)) ||
                            (dm.state == CACTUS_DEAD_KNIFE_DOWN_LEFT && ((dm.hasKnife && mset.deadDownLeftOnKnife.texture.id > 0) || mset.deadDownLeft.texture.id > 0)) ||
                            (dm.state == CACTUS_DEAD_KNIFE_DOWN_RIGHT && ((dm.hasKnife && mset.deadDownRightOnKnife.texture.id > 0) || mset.deadDownRight.texture.id > 0));
                        if (hasAnim) {
                            hasActiveKnifeOverlay = true;
                            break;
                        }
                    }
                }
                if (hasActiveKnifeOverlay) {
                    continue;
                }

                if (knifeCount >= 2 && set.idleTwoKnives.id > 0) {
                    DrawCenteredTexture(set.idleTwoKnives, visualMushPos, 72.0f);
                } else if (knifeCount == 1 && set.idleKnife.id > 0) {
                    DrawCenteredTexture(set.idleKnife, visualMushPos, 72.0f);
                } else if (set.idle.id > 0) {
                    DrawCenteredTexture(set.idle, visualMushPos, 72.0f);
                } else {
                    Color fallback = (m.type == MSH_HP) ? RED : (m.type == MSH_SHIELD) ? SKYBLUE : ORANGE;
                    DrawCircle((int)visualMushPos.x, (int)visualMushPos.y, 14, fallback);
                }
            }

            // Dying Mushrooms View Models (knife-hit overlay; mushroom stays alive)
            for (const auto& dm : dyingMushrooms) {
                Vector2 visualPos = GridToCenter(dm.pos.x, dm.pos.y);
                MushroomVisualSet& set = GetMushroomVisualSet(dm.type);

                if (dm.startDelay > 0.0f) {
                    continue;
                }

                switch (dm.state) {
                    case CACTUS_DEAD_NORMAL:
                        if (dm.hasKnife && set.deathKnife.texture.id > 0) set.deathKnife.Draw(visualPos, 72.0f);
                        else if (set.death.texture.id > 0) set.death.Draw(visualPos, 72.0f);
                        break;
                    case CACTUS_DEAD_KNIFE_TOP_RIGHT:
                        if (dm.hasKnife && set.deadTopRightOnKnife.texture.id > 0) set.deadTopRightOnKnife.Draw(visualPos, 72.0f);
                        else if (set.deadTopRight.texture.id > 0) set.deadTopRight.Draw(visualPos, 72.0f);
                        break;
                    case CACTUS_DEAD_KNIFE_TOP_LEFT:
                        if (dm.hasKnife && set.deadTopLeftOnKnife.texture.id > 0) set.deadTopLeftOnKnife.Draw(visualPos, 72.0f);
                        else if (set.deadTopLeft.texture.id > 0) set.deadTopLeft.Draw(visualPos, 72.0f);
                        break;
                    case CACTUS_DEAD_KNIFE_DOWN_LEFT:
                        if (dm.hasKnife && set.deadDownLeftOnKnife.texture.id > 0) set.deadDownLeftOnKnife.Draw(visualPos, 72.0f);
                        else if (set.deadDownLeft.texture.id > 0) set.deadDownLeft.Draw(visualPos, 72.0f);
                        break;
                    case CACTUS_DEAD_KNIFE_DOWN_RIGHT:
                        if (dm.hasKnife && set.deadDownRightOnKnife.texture.id > 0) set.deadDownRightOnKnife.Draw(visualPos, 72.0f);
                        else if (set.deadDownRight.texture.id > 0) set.deadDownRight.Draw(visualPos, 72.0f);
                        break;
                    default:
                        break;
                }
            }

            // Streak & Grace Charges HUD
            if (gameCtx.isStreakActive) {
                float centerX = (float)gameWidth / 2.0f;
                Color streakColor = (gameCtx.streakTimeRemaining <= 2.0f) ? ORANGE : GOLD;
                Color streakBorder = streakColor;

                const char* streakText = TextFormat("STREAK x%.1f!", gameCtx.streakMultiplier);
                Vector2 streakTextSize = MeasureTextEx(g_Assets.mainFont, streakText, streakFontSize, 1.0f);
                float textX = centerX - (streakTextSize.x / 2.0f)+5.0f;

                DrawTextOutlined(streakText, Vector2{ textX, streakY }, streakFontSize, 1.0f, BROWN, streakBorder);

                const float maxStreakDuration = 4.0f;
                float fillRatio = std::clamp(gameCtx.streakTimeRemaining / maxStreakDuration, 0.0f, 1.0f);
                float currentLineWidth = streakTextSize.x * fillRatio;

                float lineY = streakY + streakFontSize + streakBarGap;
                float lineX = centerX - (currentLineWidth / 2.0f);

                DrawRectangle((int)lineX, (int)lineY, (int)currentLineWidth, (int)streakBarHeight, streakColor);

                const char* graceText = IsShieldActive(shieldEndTime)
                    ? "GRACE: INF"
                    : TextFormat("GRACE: %d/%d", gameCtx.currentGraceCharges, gameCtx.maxGraceCapacity);

                Vector2 graceTextSize = MeasureTextEx(g_Assets.mainFont, graceText, graceFontSize, 1.0f);
                Color graceColor = IsShieldActive(shieldEndTime) ? SKYBLUE : ORANGE;

                DrawTextEx(g_Assets.mainFont, graceText, Vector2{ centerX - (graceTextSize.x / 2.0f), lineY + graceGap }, graceFontSize, 1.0f, graceColor);
            }

            // Game Over Overlay
            if (gameState == STATE_GAME_OVER) {
                DrawRectangle(0, 0, gameWidth, gameHeight, Fade(BLACK, 0.7f));
                
                // Centered Game Over Title
                Vector2 gameOverSize = MeasureTextEx(g_Assets.mainFont, "GAME OVER", 30.0f, 1.0f);
                DrawTextEx(g_Assets.mainFont, "GAME OVER", Vector2{ ((float)gameWidth - gameOverSize.x) / 2.0f, 260.0f }, 30.0f, 1.0f, RED);

                // 1. Restart Button
                Color restartBtnColor = CheckCollisionPointRec(mousePoint, restartBtn) ? LIGHTGRAY : DARKGRAY;
                DrawRectangleRec(restartBtn, restartBtnColor);
                DrawRectangleLinesEx(restartBtn, 3, WHITE);
                
                Vector2 restartTextSize = MeasureTextEx(g_Assets.mainFont, "RESTART", 20.0f, 1.0f);
                DrawTextEx(g_Assets.mainFont, "RESTART", Vector2{ restartBtn.x + (restartBtn.width - restartTextSize.x) / 2.0f, restartBtn.y + 15.0f }, 20.0f, 1.0f, WHITE);

                // 2. Exit to Menu Button
                Color exitBtnColor = CheckCollisionPointRec(mousePoint, exitGameBtn) ? MAROON : RED;
                DrawRectangleRec(exitGameBtn, exitBtnColor);
                DrawRectangleLinesEx(exitGameBtn, 3, WHITE);

                Vector2 exitTextSize = MeasureTextEx(g_Assets.mainFont, "EXIT TO MENU", 15.0f, 1.0f);
                DrawTextEx(g_Assets.mainFont, "EXIT TO MENU", Vector2{ exitGameBtn.x + (exitGameBtn.width - exitTextSize.x) / 2.0f, exitGameBtn.y + 17.0f }, 15.0f, 1.0f, WHITE);
            }
        };
        
        // RENDER
        BeginTextureMode(target);

        switch (currentScene) 
            {
                case SCENE_MAIN_MENU:
{
                    DrawBackgroundWithOverlay(g_Assets.bgOverlayMenu);

                    Rectangle logoDst = { 0.0f, 0.0f, (float)gameWidth, (float)gameHeight };

                    if (g_Assets.menuLogoAnim.bakedFrames && !g_Assets.menuLogoAnim.frameTextures.empty()) {
                        int frameIdx = logoIsFrozen ? 0 : g_Assets.menuLogoAnim.currentFrame;
                        frameIdx = std::clamp(frameIdx, 0, (int)g_Assets.menuLogoAnim.frameTextures.size() - 1);
                        Texture2D frameTex = g_Assets.menuLogoAnim.frameTextures[(size_t)frameIdx];
                        if (frameTex.id > 0 && frameTex.width > 0 && frameTex.height > 0) {
                            Rectangle logoSrc = { 0.0f, 0.0f, (float)frameTex.width, (float)frameTex.height };
                            DrawTexturePro(frameTex, logoSrc, logoDst, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
                        }
                    } else if (g_Assets.menuLogoAnim.texture.id > 0) {
                        Rectangle logoSrc = { 0.0f, 0.0f, (float)g_Assets.menuLogoAnim.texture.width, (float)g_Assets.menuLogoAnim.texture.height };
                        DrawTexturePro(g_Assets.menuLogoAnim.texture, logoSrc, logoDst, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
                    } else {
                        DrawTextEx(g_Assets.mainFont, "CACTUS GRID", Vector2{ 50.0f, 100.0f }, 26.0f, 1.0f, DARKGREEN);
                    }

                    auto DrawTextOutlined = [&](const char* text, Vector2 pos, float fontSize, float spacing, Color textColor, Color outlineColor = BLACK, float thickness = 1.0f) {
                        // 4-way cross
                        DrawTextEx(g_Assets.mainFont, text, Vector2{ pos.x - thickness, pos.y }, fontSize, spacing, outlineColor);
                        DrawTextEx(g_Assets.mainFont, text, Vector2{ pos.x + thickness, pos.y }, fontSize, spacing, outlineColor);
                        DrawTextEx(g_Assets.mainFont, text, Vector2{ pos.x, pos.y - thickness }, fontSize, spacing, outlineColor);
                        DrawTextEx(g_Assets.mainFont, text, Vector2{ pos.x, pos.y + thickness }, fontSize, spacing, outlineColor);

                        // Diagonals
                        DrawTextEx(g_Assets.mainFont, text, Vector2{ pos.x - thickness, pos.y - thickness }, fontSize, spacing, outlineColor);
                        DrawTextEx(g_Assets.mainFont, text, Vector2{ pos.x + thickness, pos.y - thickness }, fontSize, spacing, outlineColor);
                        DrawTextEx(g_Assets.mainFont, text, Vector2{ pos.x - thickness, pos.y + thickness }, fontSize, spacing, outlineColor);
                        DrawTextEx(g_Assets.mainFont, text, Vector2{ pos.x + thickness, pos.y + thickness }, fontSize, spacing, outlineColor);

                        // Foreground text
                        DrawTextEx(g_Assets.mainFont, text, pos, fontSize, spacing, textColor);
                    };

                    // 2. Buttons & HUD on top
                    playButton.Draw(DARKBLUE, "PLAY");
                    upgradesButton.Draw(DARKGREEN, "SHOP");
                    settingsButton.Draw(DARKGRAY, "*");

                    DrawTextEx(g_Assets.mainFont, TextFormat("%d", totalFlowers), Vector2{ 155.0f, 225.0f }, 15.0f, 1.0f, PINK);
                    
                    const Vector2 menuHiScorePos      = { 130.0f, 265.0f }; // move below/beside flowers as needed
                    const float   menuHiScoreFontSize = 15.0f;
                    const float   menuHiScoreSpacing  = 1.0f;

                    // Plain version:
                    DrawTextOutlined(
                        TextFormat("%d", highestScore),
                        menuHiScorePos,
                        menuHiScoreFontSize,
                        menuHiScoreSpacing,
                        BLACK, // inner text color
                        GOLD   // border/outline color
                    );
                    // 2. Settings Overlay (Main Menu)
                    if (showSettings) {
                        DrawRectangle(0, 0, gameWidth, gameHeight, Fade(BLACK, 0.85f));

                        DrawRectangleRec(backBtn, DARKGRAY);
                        DrawTextEx(g_Assets.mainFont, "< BACK", Vector2{ backBtn.x + 8.0f, backBtn.y + 7.0f }, 14.0f, 1.0f, WHITE);
                        DrawTextEx(g_Assets.mainFont, "SETTINGS", Vector2{ 120.0f, 20.0f }, 20.0f, 1.0f, WHITE);
                        
                        DrawTextEx(g_Assets.mainFont, TextFormat("Volume: %d%%", (int)(volume * 100)), Vector2{ 50.0f, 280.0f }, 15.0f, 1.0f, WHITE);
                        DrawRectangleRec(volBar, LIGHTGRAY);
                        DrawRectangle(volBar.x, volBar.y, volBar.width * volume, volBar.height, BLUE);
                        DrawRectangleLinesEx(volBar, 2, WHITE);
                    }
                    break;
                }

                case SCENE_UPGRADES: 
                {
                    DrawBackgroundWithOverlay(g_Assets.bgOverlayShop);

                    shopBackButton.Draw(DARKGRAY, "<");
                    DrawTextEx(g_Assets.mainFont, "UPGRADES", Vector2{ 107.0f, 20.0f }, 18.0f, 1.0f, BLACK);
                    DrawTextEx(g_Assets.mainFont, TextFormat("FLOWERS: %d", totalFlowers), Vector2{ 70.0f, 60.0f }, 15.0f, 1.0f, PINK);

                    auto DrawRow = [&](const UpgradeButton& btn, const char* label,
                   const std::string& fromStr, const std::string& toStr, bool hasNext,
                   int cost, bool maxed) {
                        btn.Draw(
                            label, fromStr, toStr, hasNext, cost, maxed, totalFlowers,
                            g_Assets.upgradeBtnAvailableTex,
                            g_Assets.upgradeBtnPressedTex,
                            g_Assets.upgradeBtnLockedTex
                        );
                    };

                    bool hpMax = playerUpgrades.playerHpLvl >= 8;
                    DrawRow(
                        btnPlayerHp, "Max HP",
                        TextFormat("%d", GetMaxPlayerHp(playerUpgrades.playerHpLvl)),
                        TextFormat("%d HP", GetMaxPlayerHp(playerUpgrades.playerHpLvl + 1)),
                        !hpMax, GetStandardUpgradeCost(playerUpgrades.playerHpLvl), hpMax
                    );

                    bool shieldMax = playerUpgrades.shieldLvl >= 6;
                    DrawRow(
                        btnShield, "Shield Dur.",
                        TextFormat("%.0fs", GetShieldDuration(playerUpgrades.shieldLvl)),
                        TextFormat("%.0fs", GetShieldDuration(playerUpgrades.shieldLvl + 1)),
                        !shieldMax, GetStandardUpgradeCost(playerUpgrades.shieldLvl), shieldMax
                    );

                    bool mushHpMax = playerUpgrades.hpMushroomLvl >= 9;
                    DrawRow(
                        btnMushHp, "Mush HP",
                        TextFormat("+%d", GetMushroomHpBonus(playerUpgrades.hpMushroomLvl)),
                        TextFormat("+%d", GetMushroomHpBonus(playerUpgrades.hpMushroomLvl + 1)),
                        !mushHpMax, GetStandardUpgradeCost(playerUpgrades.hpMushroomLvl), mushHpMax
                    );

                    bool mushKillMax = playerUpgrades.killMushroomLvl >= 2;
                    DrawRow(
                        btnMushKill, "Mush Kills",
                        TextFormat("%d", GetMushroomCactusKills(playerUpgrades.killMushroomLvl)),
                        TextFormat("%d", GetMushroomCactusKills(playerUpgrades.killMushroomLvl + 1)),
                        !mushKillMax, GetKillMushroomCost(playerUpgrades.killMushroomLvl), mushKillMax
                    );

                    bool spawnMax = playerUpgrades.mushSpawnRateLvl >= 8;
                    DrawRow(
                        btnSpawnRate, "Mush Spawn",
                        TextFormat("%d%%", GetMushroomSpawnChance(playerUpgrades.mushSpawnRateLvl)),
                        TextFormat("%d%%", GetMushroomSpawnChance(playerUpgrades.mushSpawnRateLvl + 1)),
                        !spawnMax, GetStandardUpgradeCost(playerUpgrades.mushSpawnRateLvl), spawnMax
                    );

                    bool knifeMax = playerUpgrades.knifeLvl >= 1;
                    DrawRow(
                        btnKnives, "Knives",
                        "1", "2",
                        !knifeMax, 5000, knifeMax
                    );
break;
                }

                case SCENE_GAME: 
                {
                    DrawBackgroundWithOverlay(g_Assets.bgOverlayGame, true);

                    DrawGameScene();

                    if (gameState != STATE_GAME_OVER) {
                        pauseButton.Draw(DARKGRAY, "*");
                    }

                    if (showSettings) {
                        DrawRectangle(0, 0, gameWidth, gameHeight, Fade(BLACK, 0.85f));
                        DrawRectangleRec(backBtn, DARKGRAY);
                        DrawTextEx(g_Assets.mainFont, "< BACK", Vector2{ backBtn.x + 8.0f, backBtn.y + 7.0f }, 14.0f, 1.0f, WHITE);
                        DrawTextEx(g_Assets.mainFont, "SETTINGS", Vector2{ 120.0f, 20.0f }, 20.0f, 1.0f, WHITE);

                        DrawTextEx(g_Assets.mainFont, TextFormat("Volume: %d%%", (int)(volume * 100)), Vector2{ 50.0f, 280.0f }, 15.0f, 1.0f, WHITE);
                        DrawRectangleRec(volBar, LIGHTGRAY);
                        DrawRectangle(volBar.x, volBar.y, volBar.width * volume, volBar.height, BLUE);
                        DrawRectangleLinesEx(volBar, 2, WHITE);
                    }
                    else if (isPaused) {
                        DrawRectangle(0, 0, gameWidth, gameHeight, Fade(BLACK, 0.6f));
                        DrawTextEx(g_Assets.mainFont, "PAUSED", Vector2{ 120.0f, 140.0f }, 26.0f, 1.0f, WHITE);

                        DrawRectangleRec(proceedBtn, DARKBLUE);
                        DrawTextEx(g_Assets.mainFont, "PROCEED", Vector2{ proceedBtn.x + 30.0f, proceedBtn.y + 14.0f }, 16.0f, 1.0f, WHITE);

                        DrawRectangleRec(pauseSettingsBtn, DARKGRAY);
                        DrawTextEx(g_Assets.mainFont, "SETTINGS", Vector2{ pauseSettingsBtn.x + 25.0f, pauseSettingsBtn.y + 14.0f }, 16.0f, 1.0f, WHITE);

                        DrawRectangleRec(exitBtn, RED);
                        DrawTextEx(g_Assets.mainFont, "EXIT TO MENU", Vector2{ exitBtn.x + 12.0f, exitBtn.y + 14.0f }, 15.0f, 1.0f, WHITE);
                    }
                    break;
                }
            }
                
        EndTextureMode();

        BeginDrawing();
            ClearBackground(BLACK);

            Rectangle srcRec = { 0.0f, 0.0f, (float)gameWidth, (float)-gameHeight };
            Rectangle destRec = { 0.0f, 0.0f, (float)GetScreenWidth(), (float)GetScreenHeight() };

            DrawTexturePro(target.texture, srcRec, destRec, { 0, 0 }, 0.0f, WHITE);
        EndDrawing();
    }

    UnloadAllGameAssets();
    UnloadRenderTexture(target);
    CloseWindow();
    return 0;
}
