#pragma once
#include "raylib.h"
#include <vector>
#include <string>
#include <unordered_map>

// Helper wrapper for animated GIFs or Sprites
struct AnimatedSprite {
    Image animImage;
    Texture2D texture;
    int totalFrames = 0;
    int currentFrame = 0;
    int frameDelay = 0;
    int frameDelayCounter = 0;
    bool isOneShot = false;
    bool isFinished = false;

    void LoadGif(const char* filePath, int delay);
    void Update(); 
    void Draw(Vector2 centerPos, float targetWidth, Color tint = WHITE, bool flipHorizontal = false);
    void Reset();
    void Unload();

    std::vector<Texture2D> frameTextures;
    bool bakedFrames = false;

    void BakeFrameTextures();
    void UnloadBakedFrames();
    void DrawFrame(Vector2 position, float targetWidth, int frameIndex, Color tint = WHITE, bool flipX = false) const;
};

// Player Visual States
enum PlayerAnimState {
    PLAYER_ANIM_IDLE,
    PLAYER_ANIM_MOVE_LEFT,
    PLAYER_ANIM_MOVE_RIGHT,
    PLAYER_ANIM_MOVE_UP,
    PLAYER_ANIM_MOVE_DOWN,
    PLAYER_ANIM_DASH_LEFT,
    PLAYER_ANIM_DASH_RIGHT,
    PLAYER_ANIM_DASH_UP,
    PLAYER_ANIM_DASH_DOWN,
    PLAYER_ANIM_THROW_UP_RIGHT,
    PLAYER_ANIM_THROW_UP_LEFT,
    PLAYER_ANIM_THROW_DOWN_RIGHT,
    PLAYER_ANIM_THROW_DOWN_LEFT,
    PLAYER_ANIM_DEAD,
    PLAYER_ANIM_FALL,
    PLAYER_ANIM_TAKE_DAMAGE,
    PLAYER_ANIM_ATTACK_LEFT,
    PLAYER_ANIM_ATTACK_RIGHT,
    PLAYER_ANIM_ATTACK_UP,
    PLAYER_ANIM_ATTACK_DOWN
};

enum CactusAnimState {
    CACTUS_IDLE,
    CACTUS_DEAD_NORMAL,
    CACTUS_DEAD_KNIFE_TOP_RIGHT,
    CACTUS_DEAD_KNIFE_TOP_LEFT,
    CACTUS_DEAD_KNIFE_DOWN_LEFT,
    CACTUS_DEAD_KNIFE_DOWN_RIGHT
};