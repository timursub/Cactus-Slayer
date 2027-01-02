// Save/load test against the real SaveSystem.cpp. Run with: make test
// Works in a temporary folder, so your own save.data is never touched.
#include "SaveSystem.hpp"
#include "raylib.h"
#include <filesystem>
#include <fstream>
#include <iostream>

static int failures = 0;

static void Check(const char* what, int actual, int expected) {
    bool ok = actual == expected;
    if (!ok) failures++;
    std::cout << (ok ? "ok    " : "FAIL  ") << what << ": " << actual;
    if (!ok) std::cout << " (expected " << expected << ")";
    std::cout << "\n";
}

struct Loaded {
    int highestScore = 0;
    int flowers = 0;
    PlayerUpgrades upgrades;
};

// Same calls main() makes at launch
static Loaded Launch() {
    Loaded s;
    LoadGameData(s.highestScore, s.upgrades);
    s.flowers = LoadStorageValue(STORAGE_POS_FLOWERS);
    return s;
}

int main() {
    namespace fs = std::filesystem;
    fs::path dir = fs::temp_directory_path() / "cactus_save_test";
    fs::remove_all(dir);
    fs::create_directories(dir);
    fs::current_path(dir);
    SetTraceLogLevel(LOG_WARNING);

    std::cout << "-- New player: flowers before the first high score\n";
    SaveStorageValue(STORAGE_POS_FLOWERS, 7);
    Check("flowers", Launch().flowers, 7);

    std::cout << "-- Old save.data: score, flowers, then six upgrade levels\n";
    const int oldSave[8] = { 9000, 1200, 1, 2, 1, 3, 4, 1 };
    std::ofstream("save.data", std::ios::binary | std::ios::trunc)
        .write(reinterpret_cast<const char*>(oldSave), sizeof(oldSave));
    Loaded s = Launch();
    Check("high score", s.highestScore, 9000);
    Check("flowers", s.flowers, 1200);
    Check("shield", s.upgrades.shieldLvl, 1);
    Check("hp mushroom", s.upgrades.hpMushroomLvl, 2);
    Check("kill mushroom", s.upgrades.killMushroomLvl, 1);
    Check("spawn rate", s.upgrades.mushSpawnRateLvl, 3);
    Check("player hp", s.upgrades.playerHpLvl, 4);
    Check("knife", s.upgrades.knifeLvl, 1);

    std::cout << "-- Buy a shield level, then relaunch\n";
    s.flowers -= 1000;
    s.upgrades.shieldLvl++;
    SaveStorageValue(STORAGE_POS_FLOWERS, s.flowers);
    SaveGameData(s.highestScore, s.upgrades);
    s = Launch();
    Check("flowers stay spent", s.flowers, 200);
    Check("shield", s.upgrades.shieldLvl, 2);

    std::cout << "-- Earn flowers, set a high score, then relaunch\n";
    s.flowers += 50;
    SaveStorageValue(STORAGE_POS_FLOWERS, s.flowers);
    SaveGameData(9500, s.upgrades);
    s = Launch();
    Check("earned flowers kept", s.flowers, 250);
    Check("high score", s.highestScore, 9500);
    Check("shield", s.upgrades.shieldLvl, 2);
    Check("knife", s.upgrades.knifeLvl, 1);

    std::cout << "-- Control mode: default, change, survive a high score save\n";
    std::ofstream("save.data", std::ios::binary | std::ios::trunc)
        .write(reinterpret_cast<const char*>(oldSave), sizeof(oldSave));
    Check("old save defaults to keys", LoadControlMode(), CONTROL_KEYS);
    SaveControlMode(CONTROL_SWIPE);
    s = Launch();
    Check("mode", LoadControlMode(), CONTROL_SWIPE);
    Check("old high score kept", s.highestScore, 9000);
    Check("old shield kept", s.upgrades.shieldLvl, 1);
    SaveGameData(9900, s.upgrades);
    Check("mode after high score", LoadControlMode(), CONTROL_SWIPE);
    SaveStorageValue(STORAGE_POS_CONTROL_MODE, 77);
    Check("bad value falls back to keys", LoadControlMode(), CONTROL_KEYS);

    fs::remove("save.data");
    Check("no save file", LoadControlMode(), CONTROL_KEYS);
    SaveControlMode(CONTROL_TOUCH);
    Check("first thing ever saved", LoadControlMode(), CONTROL_TOUCH);
    Check("flowers still zero", Launch().flowers, 0);

    fs::current_path(fs::temp_directory_path());
    fs::remove_all(dir);
    std::cout << (failures ? "FAILED\n" : "All save checks passed\n");
    return failures ? 1 : 0;
}
