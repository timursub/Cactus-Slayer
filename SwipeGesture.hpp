#ifndef SWIPE_GESTURE_HPP
#define SWIPE_GESTURE_HPP

#include "Types.hpp"
#include <cmath>

// Turns one mouse drag or finger drag into at most one action. No raylib and no game rules:
// main.cpp feeds it the pointer, in virtual 360x640 pixels, and decides what the action does.

const float SWIPE_MIN_DISTANCE  = 30.0f; // Shorter drags do nothing
const float SWIPE_CARDINAL_DEG  = 25.0f; // Within this many degrees of an axis is a straight swipe, the rest is diagonal
const float SWIPE_HOLD_TIME     = 0.13f; // Seconds the pointer must rest to count as a hold
const float SWIPE_HOLD_WOBBLE   = 8.0f;  // Moving further than this means it is not resting yet

enum SwipeAction {
    SWIPE_NONE,
    SWIPE_RELEASED, // Swiped and let go
    SWIPE_HELD      // Swiped straight, then held. Fires while the pointer is still down
};

// Snaps a drag to one of 8 directions. {0, 0} if it is too short.
inline Position GetSwipeDir(float dx, float dy) {
    if (std::hypot(dx, dy) < SWIPE_MIN_DISTANCE) return { 0, 0 };

    const float cutoff = std::tan(SWIPE_CARDINAL_DEG * 3.14159265f / 180.0f);
    const float ax = std::abs(dx), ay = std::abs(dy);
    Position dir = { dx > 0 ? 1 : -1, dy > 0 ? 1 : -1 };
    if (ay <= ax * cutoff) dir.y = 0;
    else if (ax <= ay * cutoff) dir.x = 0;
    return dir;
}

struct SwipeGesture {
    bool active = false; // False after a hold fires, so the release that follows does nothing
    float startX = 0, startY = 0;
    float restX = 0, restY = 0;
    float restTime = 0;

    void Begin(float x, float y) {
        active = true;
        startX = restX = x;
        startY = restY = y;
        restTime = 0;
    }

    void Cancel() { active = false; }

    // Call every frame after Begin. dir is only meaningful when the result is not SWIPE_NONE.
    SwipeAction Update(float x, float y, bool isDown, float dt, Position& dir) {
        if (!active) return SWIPE_NONE;
        dir = GetSwipeDir(x - startX, y - startY);

        if (!isDown) {
            active = false;
            return dir == Position{ 0, 0 } ? SWIPE_NONE : SWIPE_RELEASED;
        }

        if (std::hypot(x - restX, y - restY) > SWIPE_HOLD_WOBBLE) {
            restX = x;
            restY = y;
            restTime = 0;
            return SWIPE_NONE;
        }
        restTime += dt;

        bool isStraight = (dir.x == 0) != (dir.y == 0);
        if (isStraight && restTime >= SWIPE_HOLD_TIME) {
            active = false;
            return SWIPE_HELD;
        }
        return SWIPE_NONE;
    }
};

#endif // SWIPE_GESTURE_HPP
