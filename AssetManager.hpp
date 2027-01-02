#pragma once
#include "raylib.h"
#include "Animation.hpp"

struct MushroomVisualSet {
    // Static idle PNGs
    Texture2D idle = { 0 };
    Texture2D idleKnife = { 0 };
    Texture2D idleTwoKnives = { 0 };

    // Grow one-shot GIFs
    AnimatedSprite grow;
    AnimatedSprite growOneKnife;
    AnimatedSprite growTwoKnives;

    // Normal death / pickup GIFs
    AnimatedSprite death;
    AnimatedSprite deathKnife;

    // Diagonal knife deaths (no prior knife on cell)
    AnimatedSprite deadTopRight;
    AnimatedSprite deadTopLeft;
    AnimatedSprite deadDownLeft;
    AnimatedSprite deadDownRight;

    // Diagonal knife deaths (knife already on cell)
    AnimatedSprite deadTopRightOnKnife;
    AnimatedSprite deadTopLeftOnKnife;
    AnimatedSprite deadDownLeftOnKnife;
    AnimatedSprite deadDownRightOnKnife;
};

struct KnifeCellVisualSet {
    Texture2D oneKnifeTex = { 0 };
    Texture2D twoKnivesTex = { 0 };

    AnimatedSprite hitTopRight;
    AnimatedSprite hitTopLeft;
    AnimatedSprite hitDownLeft;
    AnimatedSprite hitDownRight;

    AnimatedSprite hitTopRightOnKnife;
    AnimatedSprite hitTopLeftOnKnife;
    AnimatedSprite hitDownLeftOnKnife;
    AnimatedSprite hitDownRightOnKnife;
};

enum SoundId {
    SND_CLICK,
    SND_MOVE,
    SND_DASH,
    SND_KNIFE_THROW,
    SND_KNIFE_HIT,
    SND_MELEE_HIT,
    SND_CACTUS_DEATH_1,
    SND_CACTUS_DEATH_2,
    SND_MUSH_HP,
    SND_MUSH_SHIELD,
    SND_MUSH_KILL,
    SND_FLOWER_BONUS,
    SND_STREAK,
    SND_FALL,
    SND_TAKE_DAMAGE,
    SND_DEATH,
    SND_COUNT
};

struct GameAssets {
    // Audio (indexed by SoundId)
    Sound sounds[SND_COUNT] = {};

    // Backgrounds & Screens
    Texture2D bgMain;
    
    // Fonts
    Font mainFont;
    
    // Objects
    Texture2D cactusTexture;
    Texture2D mushHpTexture;
    Texture2D mushShieldTexture;
    Texture2D mushKillTexture;
    Texture2D cellTextures[3];

    // UI
         //game screen
    Texture2D dashBarTextures[4] = { { 0 }, { 0 }, { 0 }, { 0 } }; 
    Texture2D flowerBarTextures[4] = { { 0 }, { 0 }, { 0 }, { 0 } }; 
    Texture2D pauseBtnNormal = { 0 };
    Texture2D pauseBtnPressed = { 0 };

        //main menue UI
    AnimatedSprite menuLogoAnim;
    Texture2D playBtnNormal = { 0 };
    Texture2D playBtnPressed = { 0 };

    Texture2D upgradesBtnNormal = { 0 };
    Texture2D upgradesBtnPressed = { 0 };

    Texture2D settingsBtnNormal = { 0 };
    Texture2D settingsBtnPressed = { 0 };

        //Upgade screen UI
    Texture2D upgradeBtnAvailableTex = { 0 };
    Texture2D upgradeBtnPressedTex   = { 0 };
    Texture2D upgradeBtnLockedTex    = { 0 }; // not enough flowers 
    Texture2D shopBackBtnNormal = { 0 };
    Texture2D shopBackBtnPressed = { 0 };

    //screenOverlays
    Texture2D bgOverlayMenu;
    Texture2D bgOverlayShop;
    Texture2D bgOverlayGame;

    //Shadow
    Texture2D entityShadow;

    //Shield
    AnimatedSprite shieldAnim;

    // Player Animations Map
    AnimatedSprite playerIdle;
    AnimatedSprite playerDeath;
    AnimatedSprite playerFall;
    AnimatedSprite playerTakeDamage;
    Texture2D playerDeadTex;
    AnimatedSprite playerMoveLeft;
    AnimatedSprite playerMoveRight;
    AnimatedSprite playerMoveUp;
    AnimatedSprite playerMoveDown;
    AnimatedSprite playerDashSide;
    AnimatedSprite playerDashUp;
    AnimatedSprite playerDashDown;
    AnimatedSprite playerThrowUp;
    AnimatedSprite playerThrowDown;
    AnimatedSprite playerAttackSide;
    AnimatedSprite playerAttackUp;
    AnimatedSprite playerAttackDown;

// Cactus Textures & Animations
    Texture2D cactusIdle;                    // Static idle PNG (no knife)
    Texture2D cactusIdleKnife;               // Static idle PNG fallback if cactus grows on a knife
    Texture2D cactusIdleTwoKnives;           // Static idle PNG (2 knives on cell)

    // Grow Animations (one-shot GIFs)
    AnimatedSprite cactusGrow;                 // Empty cell
    AnimatedSprite cactusGrowOneKnife;         // 1 knife on cell
    AnimatedSprite cactusGrowTwoKnives;        // 2 knives on cell

    // Normal Deaths (move / dash / mushroom)
    AnimatedSprite cactusDeath;              // No knife on cell
    AnimatedSprite cactusDeathKnife;         // Knife already on cell

    // Diagonal Knife Deaths (no prior knife on cell)
    AnimatedSprite cactusDeadKnifeTopRight;
    AnimatedSprite cactusDeadKnifeTopLeft;
    AnimatedSprite cactusDeadKnifeDownLeft;
    AnimatedSprite cactusDeadKnifeDownRight;

    // Diagonal Knife Deaths (knife ALREADY on cactus cell)
    AnimatedSprite cactusDeadKnifeTopRightOnKnife;
    AnimatedSprite cactusDeadKnifeTopLeftOnKnife;
    AnimatedSprite cactusDeadKnifeDownLeftOnKnife;
    AnimatedSprite cactusDeadKnifeDownRightOnKnife;

    // Animation Timer state
    PlayerAnimState currentHeroState = PLAYER_ANIM_IDLE;
    float animStateTimer = 0.0f;

//Mashroom Visual Sets
    MushroomVisualSet mushHp;
    MushroomVisualSet mushShield;
    MushroomVisualSet mushKill;

    // Knife Cell Visual Set

    KnifeCellVisualSet knifeCellVisuals;
};



// Global Asset Instance Accessor
extern GameAssets g_Assets;

void LoadAllGameAssets();
void UnloadAllGameAssets();
void UpdateAssetAnimations(float dt);
void SetPlayerAnimationState(PlayerAnimState newState, float duration = 0.0f);
void PlayGameSound(SoundId id);