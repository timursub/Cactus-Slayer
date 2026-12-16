#include "AssetManager.hpp"

GameAssets g_Assets;

void LoadAllGameAssets() {
    // 1. Background
    g_Assets.bgMain = LoadTexture("Assets/Screens/Base_Background.png");
    SetTextureFilter(g_Assets.bgMain, TEXTURE_FILTER_POINT);

    const char* cellPaths[3] = {
        "Assets/UI/cell01.png",
        "Assets/UI/cell02.png",
        "Assets/UI/cell03.png"
    };
    for (int i = 0; i < 3; i++) {
        if (FileExists(cellPaths[i])) {
            g_Assets.cellTextures[i] = LoadTexture(cellPaths[i]);
            SetTextureFilter(g_Assets.cellTextures[i], TEXTURE_FILTER_POINT);
        }
    }

    g_Assets.bgOverlayMenu = LoadTexture("Assets/Screens/Game_screen/Main_menue_screen.png");
    g_Assets.bgOverlayShop = LoadTexture("Assets/Screens/Game_screen/Upgrades_screen.png");
    g_Assets.bgOverlayGame = LoadTexture("Assets/Screens/Game_screen/Game_UI.png");

    // 2. Base Idle GIF
    g_Assets.playerIdle.LoadGif("Assets/Ninja/Ninja.gif", 8);

    // Take Damage GIF (when hit by cactus)
    if (FileExists("/Users/timursabirov/Programing/CactusCombat/Assets/Ninja/Ninja_takeDamage.gif")) {
        g_Assets.playerTakeDamage.LoadGif("/Users/timursabirov/Programing/CactusCombat/Assets/Ninja/Ninja_takeDamage.gif", 4);
        g_Assets.playerTakeDamage.isOneShot = true;
    } else {
        g_Assets.playerTakeDamage = g_Assets.playerIdle;
    }

    // Fall Penalty GIF 
    if (FileExists("Assets/Ninja/Ninja_fall.gif")) {
        g_Assets.playerFall.LoadGif("Assets/Ninja/Ninja_fall.gif", 5);
        g_Assets.playerFall.isOneShot = true;
    } else {
        g_Assets.playerFall = g_Assets.playerIdle;
    }

    // Death GIF 
    if (FileExists("Assets/Ninja/Ninja_death.gif")) {
        g_Assets.playerDeath.LoadGif("Assets/Ninja/Ninja_death.gif", 7);
        g_Assets.playerDeath.isOneShot = true;
    } else {
        g_Assets.playerDeath = g_Assets.playerIdle;
    }

    if (FileExists("Assets/Ninja/Ninja_diead.png")) {
        g_Assets.playerDeadTex = LoadTexture("Assets/Ninja/Ninja_diead.png");
        SetTextureFilter(g_Assets.playerDeadTex, TEXTURE_FILTER_POINT);
    }

    // Inside LoadAllGameAssets() in AssetManager.cpp:
    if (FileExists("Assets/Ninja/Ninja_roll.gif")) {
        g_Assets.playerMoveRight.LoadGif("Assets/Ninja/Ninja_roll.gif", 7);
        g_Assets.playerMoveLeft = g_Assets.playerMoveRight;
        g_Assets.playerMoveUp = g_Assets.playerMoveRight;
        g_Assets.playerMoveDown = g_Assets.playerMoveRight;
    } else {
        g_Assets.playerMoveRight = g_Assets.playerIdle;
        g_Assets.playerMoveLeft = g_Assets.playerIdle;
        g_Assets.playerMoveUp = g_Assets.playerIdle;
        g_Assets.playerMoveDown = g_Assets.playerIdle;
    }

    // 3. Directional Attack GIFs
    if (FileExists("Assets/Ninja/Ninja_attack_move.gif")) {
        g_Assets.playerAttackSide.LoadGif("Assets/Ninja/Ninja_attack_move.gif", 6);
    } else {
        g_Assets.playerAttackSide = g_Assets.playerIdle;
    }

    if (FileExists("Assets/Ninja/Ninja_Attack_top.gif")) {
        g_Assets.playerAttackUp.LoadGif("Assets/Ninja/Ninja_Attack_top.gif", 6);
    } else {
        g_Assets.playerAttackUp = g_Assets.playerIdle;
    }

    if (FileExists("Assets/Ninja/Ninja_Attack_down.gif")) {
        g_Assets.playerAttackDown.LoadGif("Assets/Ninja/Ninja_Attack_down.gif", 6);
    } else {
        g_Assets.playerAttackDown = g_Assets.playerIdle;
    }

    // 4. Directional Dash GIFs
    if (FileExists("Assets/Ninja/Ninja_dash.gif")) {
        g_Assets.playerDashSide.LoadGif("Assets/Ninja/Ninja_dash.gif", 4);
    } else {
        g_Assets.playerDashSide = g_Assets.playerIdle;
    }

    if (FileExists("Assets/Ninja/Ninja_dash_top.gif")) {
        g_Assets.playerDashUp.LoadGif("Assets/Ninja/Ninja_dash_top.gif", 4);
    } else {
        g_Assets.playerDashUp = g_Assets.playerIdle;
    }
    if (FileExists("Assets/Ninja/Ninja_dash_down.gif")) {
        g_Assets.playerDashDown.LoadGif("Assets/Ninja/Ninja_dash_down.gif", 4);
    } else {
        g_Assets.playerDashDown = g_Assets.playerIdle;
    }

    // 5. Knife Throw GIFs
    if (FileExists("Assets/Ninja/Ninja_knife_top.gif")) {
        g_Assets.playerThrowUp.LoadGif("Assets/Ninja/Ninja_knife_top.gif", 3);
    } else {
        g_Assets.playerThrowUp = g_Assets.playerIdle;
    }

    if (FileExists("Assets/Ninja/Ninja_knife_down.gif")) {
        g_Assets.playerThrowDown.LoadGif("Assets/Ninja/Ninja_knife_down.gif", 3);
    } else {
        g_Assets.playerThrowDown = g_Assets.playerIdle;
    }
    
    // load font
    if (FileExists("Assets/Fonts/PressStart2P-Regular.ttf")) {
        g_Assets.mainFont = LoadFontEx("Assets/Fonts/PressStart2P-Regular.ttf", 32, NULL, 0);
        SetTextureFilter(g_Assets.mainFont.texture, TEXTURE_FILTER_POINT);
    } else {
        // Fallback to Raylib default font if file is missing
        g_Assets.mainFont = GetFontDefault();
    }
}

void UpdateAssetAnimations(float dt) {
    // 1. Advance frame counters (Update takes no arguments)
    g_Assets.playerIdle.Update();
    g_Assets.playerDeath.Update();
    g_Assets.playerFall.Update();
    g_Assets.playerTakeDamage.Update();
    g_Assets.playerMoveRight.Update();
    g_Assets.playerMoveLeft.Update();
    g_Assets.playerMoveUp.Update();
    g_Assets.playerMoveDown.Update();
    g_Assets.playerDashSide.Update();
    g_Assets.playerDashUp.Update();
    g_Assets.playerDashDown.Update();
    g_Assets.playerThrowUp.Update();
    g_Assets.playerThrowDown.Update();
    g_Assets.playerAttackSide.Update();
    g_Assets.playerAttackUp.Update();
    g_Assets.playerAttackDown.Update();

    // 2. Countdown active state timer using dt (skip auto-idle while dead)
    if (g_Assets.currentHeroState != PLAYER_ANIM_DEAD && g_Assets.animStateTimer > 0.0f) {
        g_Assets.animStateTimer -= dt;
        if (g_Assets.animStateTimer <= 0.0f) {
            g_Assets.currentHeroState = PLAYER_ANIM_IDLE;
        }
    }
}

void SetPlayerAnimationState(PlayerAnimState newState, float duration) {
    // Lock state transitions while fall penalty is playing (except death)
    if (g_Assets.currentHeroState == PLAYER_ANIM_FALL &&
        g_Assets.animStateTimer > 0.0f &&
        newState != PLAYER_ANIM_DEAD) {
        return;
    }
    // Attack and dash animations dominate take-damage animations while active
    bool isAttackOrDash = (g_Assets.currentHeroState == PLAYER_ANIM_ATTACK_RIGHT ||
                           g_Assets.currentHeroState == PLAYER_ANIM_ATTACK_LEFT  ||
                           g_Assets.currentHeroState == PLAYER_ANIM_ATTACK_UP    ||
                           g_Assets.currentHeroState == PLAYER_ANIM_ATTACK_DOWN  ||
                           g_Assets.currentHeroState == PLAYER_ANIM_DASH_RIGHT   ||
                           g_Assets.currentHeroState == PLAYER_ANIM_DASH_LEFT    ||
                           g_Assets.currentHeroState == PLAYER_ANIM_DASH_UP      ||
                           g_Assets.currentHeroState == PLAYER_ANIM_DASH_DOWN);

    if (isAttackOrDash && g_Assets.animStateTimer > 0.0f && newState == PLAYER_ANIM_TAKE_DAMAGE) {
        return;
    }
    // If we are ALREADY moving in any direction, don't reset the animation frame timer back to 0!
    bool isCurrentlyMoving = (g_Assets.currentHeroState == PLAYER_ANIM_MOVE_RIGHT ||
                              g_Assets.currentHeroState == PLAYER_ANIM_MOVE_LEFT  ||
                              g_Assets.currentHeroState == PLAYER_ANIM_MOVE_UP    ||
                              g_Assets.currentHeroState == PLAYER_ANIM_MOVE_DOWN);

    bool isNewStateMoving  = (newState == PLAYER_ANIM_MOVE_RIGHT ||
                              newState == PLAYER_ANIM_MOVE_LEFT  ||
                              newState == PLAYER_ANIM_MOVE_UP    ||
                              newState == PLAYER_ANIM_MOVE_DOWN);
    bool isThrowState = (newState == PLAYER_ANIM_THROW_UP_RIGHT   ||
                         newState == PLAYER_ANIM_THROW_UP_LEFT    ||
                         newState == PLAYER_ANIM_THROW_DOWN_RIGHT ||
                         newState == PLAYER_ANIM_THROW_DOWN_LEFT);

    if (g_Assets.currentHeroState != newState || isThrowState) {
        g_Assets.currentHeroState = newState;
        g_Assets.animStateTimer = duration;
    } else {
        // Maintain active timer without rewinding GIF frame progress
        if (duration > g_Assets.animStateTimer) {
            g_Assets.animStateTimer = duration;
        }
    }
}

    // Unload all loaded textures...
void UnloadAllGameAssets() {

    UnloadTexture(g_Assets.bgMain);
    for (int i = 0; i < 3; i++) {
        if (g_Assets.cellTextures[i].id > 0) {
            UnloadTexture(g_Assets.cellTextures[i]);
        }
    }

    UnloadTexture(g_Assets.bgOverlayMenu);
    UnloadTexture(g_Assets.bgOverlayShop);
    UnloadTexture(g_Assets.bgOverlayGame);

    g_Assets.playerIdle.Unload();
    g_Assets.playerDeath.Unload();
    g_Assets.playerFall.Unload();
    g_Assets.playerTakeDamage.Unload();
    if (g_Assets.playerDeadTex.id > 0) {
        UnloadTexture(g_Assets.playerDeadTex);
    }
    g_Assets.playerMoveRight.Unload();
    g_Assets.playerDashSide.Unload();
    g_Assets.playerDashUp.Unload();
    g_Assets.playerDashDown.Unload();
    g_Assets.playerThrowUp.Unload();
    g_Assets.playerThrowDown.Unload();
    g_Assets.playerAttackSide.Unload();
    g_Assets.playerAttackUp.Unload();
    g_Assets.playerAttackDown.Unload();

}