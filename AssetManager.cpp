#include "AssetManager.hpp"

GameAssets g_Assets;

static void LoadMushroomVisualSet(MushroomVisualSet& set, const char* folder, const char* prefix) {
    auto LoadPngPoint = [](Texture2D& tex, const char* path) {
        if (FileExists(path)) {
            tex = LoadTexture(path);
            SetTextureFilter(tex, TEXTURE_FILTER_POINT);
        } else {
            TraceLog(LOG_WARNING, "Missing mushroom PNG: %s", path);
            tex.id = 0;
        }
    };

    auto LoadOneShot = [](AnimatedSprite& sprite, const char* path, int delay) {
        if (FileExists(path)) {
            sprite.LoadGif(path, delay);
            sprite.isOneShot = true;
        } else {
            TraceLog(LOG_WARNING, "Missing mushroom GIF: %s", path);
            sprite.texture.id = 0;
            sprite.totalFrames = 0;
        }
    };

    LoadPngPoint(set.idle,          TextFormat("%s/%s_idle.png", folder, prefix));
    LoadPngPoint(set.idleKnife,     TextFormat("%s/%s_1knife.png", folder, prefix));
    LoadPngPoint(set.idleTwoKnives, TextFormat("%s/%s_2knives.png", folder, prefix));

    LoadOneShot(set.grow,          TextFormat("%s/%s_grow.gif", folder, prefix), 6);
    LoadOneShot(set.growOneKnife,  TextFormat("%s/%s_grow_1knife.gif", folder, prefix), 6);
    LoadOneShot(set.growTwoKnives, TextFormat("%s/%s_grow_2knives.gif", folder, prefix), 6);

    LoadOneShot(set.death,      TextFormat("%s/%s_death.gif", folder, prefix), 5);
    LoadOneShot(set.deathKnife, TextFormat("%s/%s_death_1knife.gif", folder, prefix), 5);

    LoadOneShot(set.deadTopRight,  TextFormat("%s/%s_death_top_right.gif", folder, prefix), 5);
    LoadOneShot(set.deadTopLeft,   TextFormat("%s/%s_death_top_left.gif", folder, prefix), 5);
    LoadOneShot(set.deadDownLeft,  TextFormat("%s/%s_death_down_left.gif", folder, prefix), 5);
    LoadOneShot(set.deadDownRight, TextFormat("%s/%s_death_down_right.gif", folder, prefix), 5);

    LoadOneShot(set.deadTopRightOnKnife,  TextFormat("%s/%s_death_top_right_on_knife.gif", folder, prefix), 5);
    LoadOneShot(set.deadTopLeftOnKnife,   TextFormat("%s/%s_death_top_left_on_knife.gif", folder, prefix), 5);
    LoadOneShot(set.deadDownLeftOnKnife,  TextFormat("%s/%s_death_down_left_on_knife.gif", folder, prefix), 5);
    LoadOneShot(set.deadDownRightOnKnife, TextFormat("%s/%s_death_down_right_on_knife.gif", folder, prefix), 5);
}

static void UpdateMushroomVisualSet(MushroomVisualSet& set) {
    auto UpdateIfLoaded = [](AnimatedSprite& sprite) {
        if (sprite.texture.id > 0) sprite.Update();
    };

    UpdateIfLoaded(set.grow);
    UpdateIfLoaded(set.growOneKnife);
    UpdateIfLoaded(set.growTwoKnives);

    UpdateIfLoaded(set.death);
    UpdateIfLoaded(set.deathKnife);

    UpdateIfLoaded(set.deadTopRight);
    UpdateIfLoaded(set.deadTopLeft);
    UpdateIfLoaded(set.deadDownLeft);
    UpdateIfLoaded(set.deadDownRight);

    UpdateIfLoaded(set.deadTopRightOnKnife);
    UpdateIfLoaded(set.deadTopLeftOnKnife);
    UpdateIfLoaded(set.deadDownLeftOnKnife);
    UpdateIfLoaded(set.deadDownRightOnKnife);
}

static void UnloadMushroomVisualSet(MushroomVisualSet& set) {
    if (set.idle.id > 0)          UnloadTexture(set.idle);
    if (set.idleKnife.id > 0)     UnloadTexture(set.idleKnife);
    if (set.idleTwoKnives.id > 0) UnloadTexture(set.idleTwoKnives);

    auto SafeUnload = [](AnimatedSprite& sprite) {
        if (sprite.texture.id > 0) sprite.Unload();
    };

    SafeUnload(set.grow);
    SafeUnload(set.growOneKnife);
    SafeUnload(set.growTwoKnives);

    SafeUnload(set.death);
    SafeUnload(set.deathKnife);

    SafeUnload(set.deadTopRight);
    SafeUnload(set.deadTopLeft);
    SafeUnload(set.deadDownLeft);
    SafeUnload(set.deadDownRight);

    SafeUnload(set.deadTopRightOnKnife);
    SafeUnload(set.deadTopLeftOnKnife);
    SafeUnload(set.deadDownLeftOnKnife);
    SafeUnload(set.deadDownRightOnKnife);
}

static void LoadGameSounds() {
    // Order must match SoundId
    const char* paths[] = {
        "Assets/Sound/Click.mp3",
        "Assets/Sound/Move.mp3",
        "Assets/Sound/Dash.mp3",
        "Assets/Sound/knife throw.mp3",
        "Assets/Sound/hit1.mp3",
        "Assets/Sound/hit2.mp3",
        "Assets/Sound/Cact_death1.mp3",
        "Assets/Sound/Cact_death2.mp3",
        "Assets/Sound/Hp.mp3",
        "Assets/Sound/Shield.mp3",
        "Assets/Sound/kill.mp3",
        "Assets/Sound/xp.mp3",
        "Assets/Sound/streak.mp3",
        "Assets/Sound/Fall.mp3",
        "Assets/Sound/take damage.mp3",
        "Assets/Sound/Death.mp3"
    };
    static_assert(sizeof(paths) / sizeof(paths[0]) == SND_COUNT, "Every SoundId needs a file");

    for (int i = 0; i < SND_COUNT; i++) {
        if (FileExists(paths[i])) {
            g_Assets.sounds[i] = LoadSound(paths[i]);
        } else {
            TraceLog(LOG_WARNING, "Missing sound: %s", paths[i]);
        }
    }
}

void PlayGameSound(SoundId id) {
    if (IsSoundValid(g_Assets.sounds[id])) PlaySound(g_Assets.sounds[id]);
}

void LoadAllGameAssets() {
    LoadGameSounds();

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



        // UI

    // Dash Bar
    const char* dashBarPaths[4] = {
        "Assets/UI/B_Dash_0.png",
        "Assets/UI/B_Dash_1.png",
        "Assets/UI/B_Dash_2.png",
        "Assets/UI/B_Dash_3.png"
    };
    for (int i = 0; i < 4; i++) {
        if (FileExists(dashBarPaths[i])) {
            g_Assets.dashBarTextures[i] = LoadTexture(dashBarPaths[i]);
            SetTextureFilter(g_Assets.dashBarTextures[i], TEXTURE_FILTER_POINT);
        } else {
            TraceLog(LOG_WARNING, "Missing dash bar PNG: %s", dashBarPaths[i]);
            g_Assets.dashBarTextures[i].id = 0;
        }
    }

    // Flowers
    const char* flowerBarPaths[4] = {
        "Assets/UI/B_Flowers_0.png",
        "Assets/UI/B_Flowers_1.png",
        "Assets/UI/B_Flowers_2.png",
        "Assets/UI/B_Flowers_3.png"
    };
    for (int i = 0; i < 4; i++) {
        if (FileExists(flowerBarPaths[i])) {
            g_Assets.flowerBarTextures[i] = LoadTexture(flowerBarPaths[i]);
            SetTextureFilter(g_Assets.flowerBarTextures[i], TEXTURE_FILTER_POINT);
        } else {
            TraceLog(LOG_WARNING, "Missing flower bar PNG: %s", flowerBarPaths[i]);
            g_Assets.flowerBarTextures[i].id = 0;
        }
    }

    // Pause Button
    const char* pauseNormalPath = "Assets/UI/B_Pause_0.png";
    const char* pausePressedPath = "Assets/UI/B_Pause_1.png";

    if (FileExists(pauseNormalPath)) {
        g_Assets.pauseBtnNormal = LoadTexture(pauseNormalPath);
        SetTextureFilter(g_Assets.pauseBtnNormal, TEXTURE_FILTER_POINT);
    }
    if (FileExists(pausePressedPath)) {
        g_Assets.pauseBtnPressed = LoadTexture(pausePressedPath);
        SetTextureFilter(g_Assets.pauseBtnPressed, TEXTURE_FILTER_POINT);
    }

    // Main Menu Logo Animation
    const char* menuLogoPath = "Assets/UI/Logo_animation.gif";
    if (FileExists(menuLogoPath)) {
        g_Assets.menuLogoAnim.LoadGif(menuLogoPath, 6);
        g_Assets.menuLogoAnim.isOneShot = true;
        g_Assets.menuLogoAnim.BakeFrameTextures();
        if (g_Assets.menuLogoAnim.texture.id > 0) {
            SetTextureFilter(g_Assets.menuLogoAnim.texture, TEXTURE_FILTER_POINT);
        }
    } else {
        TraceLog(LOG_WARNING, "Missing menu logo GIF: %s", menuLogoPath);
    }

    g_Assets.playBtnNormal     = LoadTexture("Assets/UI/Button_green_0.png");
    g_Assets.playBtnPressed    = LoadTexture("Assets/UI/Button_green_1.png");

    g_Assets.upgradesBtnNormal = LoadTexture("Assets/UI/Button play_0.png");
    g_Assets.upgradesBtnPressed= LoadTexture("Assets/UI/Button play_1.png");

    g_Assets.settingsBtnNormal = LoadTexture("Assets/UI/Settings_button_0.png");
    g_Assets.settingsBtnPressed= LoadTexture("Assets/UI/Settings_button_1.png");


    //Upgardes UI

    g_Assets.upgradeBtnAvailableTex = LoadTexture("Assets/UI/LButton_Green_0.png");
    g_Assets.upgradeBtnPressedTex   = LoadTexture("Assets/UI/LButton_Green_1.png");
    g_Assets.upgradeBtnLockedTex    = LoadTexture("Assets/UI/LButton_0.png");
    g_Assets.shopBackBtnNormal  = LoadTexture("Assets/UI/Beck_0.png");
    g_Assets.shopBackBtnPressed = LoadTexture("Assets/UI/Beck_1 copy.png");

    //Shadow

    if (FileExists("Assets/UI/Shadow.png")) {
    g_Assets.entityShadow = LoadTexture("Assets/UI/Shadow.png");
    SetTextureFilter(g_Assets.entityShadow, TEXTURE_FILTER_POINT);
    }

    //Shield

    const char* shieldPath = "Assets/UI/Shield.gif";
    if (FileExists(shieldPath)) {
        g_Assets.shieldAnim.LoadGif(shieldPath, 6);
        g_Assets.shieldAnim.BakeFrameTextures();
        if (g_Assets.shieldAnim.texture.id > 0) {
            SetTextureFilter(g_Assets.shieldAnim.texture, TEXTURE_FILTER_POINT);
        }
    } else {
        TraceLog(LOG_WARNING, "Missing shield GIF: %s", shieldPath);
    }

            //NINJA ANIMATIONS

    // 2. Base Idle GIF
    g_Assets.playerIdle.LoadGif("Assets/Ninja/Ninja.gif", 8);

    // Take Damage GIF (when hit by cactus)
    if (FileExists("Assets/Ninja/Ninja_takeDamage.gif")) {
        g_Assets.playerTakeDamage.LoadGif("Assets/Ninja/Ninja_takeDamage.gif", 4);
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
        g_Assets.playerThrowUp.isOneShot = true;
    } else {
        g_Assets.playerThrowUp = g_Assets.playerIdle;
    }

    if (FileExists("Assets/Ninja/Ninja_knife_down.gif")) {
        g_Assets.playerThrowDown.LoadGif("Assets/Ninja/Ninja_knife_down.gif", 3);
        g_Assets.playerThrowDown.isOneShot = true;
    } else {
        g_Assets.playerThrowDown = g_Assets.playerIdle;
    }

            // CACTUS ANIMATIONS

    
    if (FileExists("Assets/Cactus/Cactus.png")) {
        g_Assets.cactusIdle = LoadTexture("Assets/Cactus/Cactus.png");
        SetTextureFilter(g_Assets.cactusIdle, TEXTURE_FILTER_POINT);
    }

    if (FileExists("Assets/Cactus/Cactus_1Knife.png")) {
        g_Assets.cactusIdleKnife = LoadTexture("Assets/Cactus/Cactus_1Knife.png");
        SetTextureFilter(g_Assets.cactusIdleKnife, TEXTURE_FILTER_POINT);
    }

    if (FileExists("Assets/Cactus/Cactus_2Knifes.png")) {
        g_Assets.cactusIdleTwoKnives = LoadTexture("Assets/Cactus/Cactus_2Knifes.png");
        SetTextureFilter(g_Assets.cactusIdleTwoKnives, TEXTURE_FILTER_POINT);
    }

    auto LoadOneShotOrSkip = [](AnimatedSprite& sprite, const char* path, int delay) {
        if (FileExists(path)) {
            sprite.LoadGif(path, delay);
            sprite.isOneShot = true;
        } else {
            TraceLog(LOG_WARNING, "Missing cactus GIF: %s", path);
            sprite.texture.id = 0;
            sprite.totalFrames = 0;
        }
    };

    // Grow animations
    LoadOneShotOrSkip(g_Assets.cactusGrow,          "Assets/Cactus/Cactus_grow.gif", 6);
    LoadOneShotOrSkip(g_Assets.cactusGrowOneKnife,  "Assets/Cactus/Cactus_grow_1knife.gif", 6);
    LoadOneShotOrSkip(g_Assets.cactusGrowTwoKnives, "Assets/Cactus/Cactus_grow_2Knife.gif", 6);

    g_Assets.cactusGrow.BakeFrameTextures();
    g_Assets.cactusGrowOneKnife.BakeFrameTextures();
    g_Assets.cactusGrowTwoKnives.BakeFrameTextures();
    // Normal deaths
    LoadOneShotOrSkip(g_Assets.cactusDeath,      "Assets/Cactus/Cactus_Death.gif", 5);
    LoadOneShotOrSkip(g_Assets.cactusDeathKnife, "Assets/Cactus/Cactus_death_1knife.gif", 5);

    // Diagonal knife deaths (standard)
    LoadOneShotOrSkip(g_Assets.cactusDeadKnifeTopRight,  "Assets/Cactus/Cactus_death_knife_top_right.gif", 5);
    LoadOneShotOrSkip(g_Assets.cactusDeadKnifeTopLeft,   "Assets/Cactus/Cactus_death_knife_top_ left.gif", 5);
    LoadOneShotOrSkip(g_Assets.cactusDeadKnifeDownLeft,  "Assets/Cactus/Cactus_death_kife_down.gif", 5);
    LoadOneShotOrSkip(g_Assets.cactusDeadKnifeDownRight, "Assets/Cactus/Cactus_death_down_right.gif", 5);

    // Diagonal knife deaths (knife already on cactus cell)
    LoadOneShotOrSkip(g_Assets.cactusDeadKnifeTopRightOnKnife,  "Assets/Cactus/Cactus_death_knife_rightTop_KnifeOnTop.gif", 5);
    LoadOneShotOrSkip(g_Assets.cactusDeadKnifeTopLeftOnKnife,   "Assets/Cactus/Cactus_death_knife_topLeft_knifeOnTop.gif", 5);
    LoadOneShotOrSkip(g_Assets.cactusDeadKnifeDownLeftOnKnife,  "Assets/Cactus/Cactus_death_knife_leftDown_ knifeOnTop.gif", 5);
    LoadOneShotOrSkip(g_Assets.cactusDeadKnifeDownRightOnKnife, "Assets/Cactus/Cactus_Death_knife_rightDown_KnifeOnTop.gif", 5);
    // load font
    if (FileExists("Assets/Fonts/PressStart2P-Regular.ttf")) {
        g_Assets.mainFont = LoadFontEx("Assets/Fonts/PressStart2P-Regular.ttf", 32, NULL, 0);
        SetTextureFilter(g_Assets.mainFont.texture, TEXTURE_FILTER_POINT);
    } else {
        // Fallback to Raylib default font if file is missing
        g_Assets.mainFont = GetFontDefault();
    }


    //MASHROOM


    LoadMushroomVisualSet(g_Assets.mushHp,     "Assets/Mush/HP",     "MushHp");
    LoadMushroomVisualSet(g_Assets.mushShield, "Assets/Mush/Shield", "MushShield");
    LoadMushroomVisualSet(g_Assets.mushKill,   "Assets/Mush/Kill",   "MushKill");

    auto LoadPngKnife = [](Texture2D& tex, const char* path) {
    if (FileExists(path)) {
        tex = LoadTexture(path);
        SetTextureFilter(tex, TEXTURE_FILTER_POINT);
    } else {
        TraceLog(LOG_WARNING, "Missing knife PNG: %s", path);
        tex.id = 0;
    }
    };

    auto LoadKnifeAnim = [](AnimatedSprite& sprite, const char* path, int delay) {
    if (FileExists(path)) {
        sprite.LoadGif(path, delay);
        sprite.isOneShot = true;
        sprite.BakeFrameTextures();
    } else {
        TraceLog(LOG_WARNING, "Missing knife GIF: %s", path);
        sprite.texture.id = 0;
        sprite.totalFrames = 0;
    }
    };

    LoadPngKnife(g_Assets.knifeCellVisuals.oneKnifeTex,  "Assets/Knife/1Knife_tile.png");
    LoadPngKnife(g_Assets.knifeCellVisuals.twoKnivesTex, "Assets/Knife/2Knife_tile.png");

    LoadKnifeAnim(g_Assets.knifeCellVisuals.hitTopRight,  "Assets/Knife/1Knife_TopRight.gif",  5);
    LoadKnifeAnim(g_Assets.knifeCellVisuals.hitTopLeft,   "Assets/Knife/1Knife_TopLeft.gif",   5);
    LoadKnifeAnim(g_Assets.knifeCellVisuals.hitDownLeft,  "Assets/Knife/1Knife_DownLeft.gif",  5);
    LoadKnifeAnim(g_Assets.knifeCellVisuals.hitDownRight, "Assets/Knife/1Knife_DownRight.gif", 5);

    LoadKnifeAnim(g_Assets.knifeCellVisuals.hitTopRightOnKnife,  "Assets/Knife/2Knife_TopRight.gif",  5);
    LoadKnifeAnim(g_Assets.knifeCellVisuals.hitTopLeftOnKnife,   "Assets/Knife/2Knife_TopLeft.gif",   5);
    LoadKnifeAnim(g_Assets.knifeCellVisuals.hitDownLeftOnKnife,  "Assets/Knife/2knife_DownLeft.gif",  5);
    LoadKnifeAnim(g_Assets.knifeCellVisuals.hitDownRightOnKnife, "Assets/Knife/2knife_DownRight.gif", 5);
}

void UpdateAssetAnimations(float dt) {
    
    // 1. Advance frame counters (Update takes no arguments)
    g_Assets.playerIdle.Update();
    g_Assets.playerDeath.Update();
    g_Assets.playerFall.Update();
    g_Assets.playerTakeDamage.Update();
    g_Assets.playerMoveRight.Update();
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

    //Shield
    if (g_Assets.shieldAnim.texture.id > 0) {
        g_Assets.shieldAnim.Update();
    }

    // Advance cactus one-shot GIF frames (idle is static)
    auto UpdateIfLoaded = [](AnimatedSprite& sprite) {
        if (sprite.texture.id > 0) sprite.Update();
    };

    //UI

    UpdateIfLoaded(g_Assets.cactusDeath);
    UpdateIfLoaded(g_Assets.cactusDeathKnife);

    UpdateIfLoaded(g_Assets.cactusGrow);
    UpdateIfLoaded(g_Assets.cactusGrowOneKnife);
    UpdateIfLoaded(g_Assets.cactusGrowTwoKnives);

    UpdateIfLoaded(g_Assets.cactusDeadKnifeTopRight);
    UpdateIfLoaded(g_Assets.cactusDeadKnifeTopLeft);
    UpdateIfLoaded(g_Assets.cactusDeadKnifeDownLeft);
    UpdateIfLoaded(g_Assets.cactusDeadKnifeDownRight);

    UpdateIfLoaded(g_Assets.cactusDeadKnifeTopRightOnKnife);
    UpdateIfLoaded(g_Assets.cactusDeadKnifeTopLeftOnKnife);
    UpdateIfLoaded(g_Assets.cactusDeadKnifeDownLeftOnKnife);
    UpdateIfLoaded(g_Assets.cactusDeadKnifeDownRightOnKnife);

    UpdateMushroomVisualSet(g_Assets.mushHp);
    UpdateMushroomVisualSet(g_Assets.mushShield);
    UpdateMushroomVisualSet(g_Assets.mushKill);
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
    for (Sound& sound : g_Assets.sounds) {
        if (IsSoundValid(sound)) UnloadSound(sound);
        sound = {};
    }


    UnloadTexture(g_Assets.bgMain);
    for (int i = 0; i < 3; i++) {
        if (g_Assets.cellTextures[i].id > 0) {
            UnloadTexture(g_Assets.cellTextures[i]);
        }
    }

    UnloadTexture(g_Assets.bgOverlayMenu);
    UnloadTexture(g_Assets.bgOverlayShop);
    UnloadTexture(g_Assets.bgOverlayGame);


    // UI

    for (int i = 0; i < 4; i++) {
        if (g_Assets.dashBarTextures[i].id > 0) {
            UnloadTexture(g_Assets.dashBarTextures[i]);
            g_Assets.dashBarTextures[i] = { 0 };
        }
    }
    for (int i = 0; i < 4; i++) {
        if (g_Assets.flowerBarTextures[i].id > 0) {
            UnloadTexture(g_Assets.flowerBarTextures[i]);
            g_Assets.flowerBarTextures[i] = { 0 };
        }
    }

    if (g_Assets.pauseBtnNormal.id > 0) { UnloadTexture(g_Assets.pauseBtnNormal); g_Assets.pauseBtnNormal = { 0 }; }
    if (g_Assets.pauseBtnPressed.id > 0) { UnloadTexture(g_Assets.pauseBtnPressed); g_Assets.pauseBtnPressed = { 0 }; }

        // Main menue UI
    g_Assets.menuLogoAnim.UnloadBakedFrames();
    g_Assets.menuLogoAnim.Unload();

    if (g_Assets.playBtnNormal.id > 0)     UnloadTexture(g_Assets.playBtnNormal);
    if (g_Assets.playBtnPressed.id > 0)    UnloadTexture(g_Assets.playBtnPressed);
    if (g_Assets.upgradesBtnNormal.id > 0) UnloadTexture(g_Assets.upgradesBtnNormal);
    if (g_Assets.upgradesBtnPressed.id > 0)UnloadTexture(g_Assets.upgradesBtnPressed);
    if (g_Assets.settingsBtnNormal.id > 0) UnloadTexture(g_Assets.settingsBtnNormal);
    if (g_Assets.settingsBtnPressed.id > 0)UnloadTexture(g_Assets.settingsBtnPressed);

    //Upgrades UI
    if (g_Assets.upgradeBtnAvailableTex.id > 0) { UnloadTexture(g_Assets.upgradeBtnAvailableTex); g_Assets.upgradeBtnAvailableTex = { 0 }; }
    if (g_Assets.upgradeBtnPressedTex.id > 0)   { UnloadTexture(g_Assets.upgradeBtnPressedTex);   g_Assets.upgradeBtnPressedTex   = { 0 }; }
    if (g_Assets.upgradeBtnLockedTex.id > 0)    { UnloadTexture(g_Assets.upgradeBtnLockedTex);    g_Assets.upgradeBtnLockedTex    = { 0 }; }
    if (g_Assets.shopBackBtnNormal.id > 0)  { UnloadTexture(g_Assets.shopBackBtnNormal);  g_Assets.shopBackBtnNormal  = { 0 }; }
    if (g_Assets.shopBackBtnPressed.id > 0) { UnloadTexture(g_Assets.shopBackBtnPressed); g_Assets.shopBackBtnPressed = { 0 }; }

    // Unload shadow texture
    if (g_Assets.entityShadow.id > 0) {
    UnloadTexture(g_Assets.entityShadow);
    g_Assets.entityShadow = { 0 };
    }

    //Shield
    g_Assets.shieldAnim.UnloadBakedFrames();
    g_Assets.shieldAnim.Unload();   


    //UNLOAD NINJA ANIMATIONS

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


    

    // UNLOAD CACTUS ASSETS
    if (g_Assets.cactusIdle.id > 0)      UnloadTexture(g_Assets.cactusIdle);
    if (g_Assets.cactusIdleKnife.id > 0) UnloadTexture(g_Assets.cactusIdleKnife);
    if (g_Assets.cactusIdleTwoKnives.id > 0) UnloadTexture(g_Assets.cactusIdleTwoKnives);

    auto SafeUnload = [](AnimatedSprite& sprite) {
        if (sprite.texture.id > 0) sprite.Unload();
    };

    SafeUnload(g_Assets.cactusGrow);
    SafeUnload(g_Assets.cactusGrowOneKnife);
    SafeUnload(g_Assets.cactusGrowTwoKnives);

    g_Assets.cactusGrow.UnloadBakedFrames();
    g_Assets.cactusGrowOneKnife.UnloadBakedFrames();
    g_Assets.cactusGrowTwoKnives.UnloadBakedFrames();

    SafeUnload(g_Assets.cactusDeath);
    SafeUnload(g_Assets.cactusDeathKnife);

    SafeUnload(g_Assets.cactusDeadKnifeTopRight);
    SafeUnload(g_Assets.cactusDeadKnifeTopLeft);
    SafeUnload(g_Assets.cactusDeadKnifeDownLeft);
    SafeUnload(g_Assets.cactusDeadKnifeDownRight);

    SafeUnload(g_Assets.cactusDeadKnifeTopRightOnKnife);
    SafeUnload(g_Assets.cactusDeadKnifeTopLeftOnKnife);
    SafeUnload(g_Assets.cactusDeadKnifeDownLeftOnKnife);
    SafeUnload(g_Assets.cactusDeadKnifeDownRightOnKnife);

    UnloadMushroomVisualSet(g_Assets.mushHp);
    UnloadMushroomVisualSet(g_Assets.mushShield);
    UnloadMushroomVisualSet(g_Assets.mushKill);

    if (g_Assets.knifeCellVisuals.oneKnifeTex.id > 0) {
    UnloadTexture(g_Assets.knifeCellVisuals.oneKnifeTex);
    g_Assets.knifeCellVisuals.oneKnifeTex = { 0 };
    }
    if (g_Assets.knifeCellVisuals.twoKnivesTex.id > 0) {
        UnloadTexture(g_Assets.knifeCellVisuals.twoKnivesTex);
        g_Assets.knifeCellVisuals.twoKnivesTex = { 0 };
    }

    AnimatedSprite* knifeAnims[] = {
        &g_Assets.knifeCellVisuals.hitTopRight,
        &g_Assets.knifeCellVisuals.hitTopLeft,
        &g_Assets.knifeCellVisuals.hitDownLeft,
        &g_Assets.knifeCellVisuals.hitDownRight,
        &g_Assets.knifeCellVisuals.hitTopRightOnKnife,
        &g_Assets.knifeCellVisuals.hitTopLeftOnKnife,
        &g_Assets.knifeCellVisuals.hitDownLeftOnKnife,
        &g_Assets.knifeCellVisuals.hitDownRightOnKnife
    };
    for (AnimatedSprite* anim : knifeAnims) {
        anim->UnloadBakedFrames();
        if (anim->texture.id > 0) {
            UnloadTexture(anim->texture);
            anim->texture = { 0 };
        }
    }

}