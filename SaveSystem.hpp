#ifndef SAVE_SYSTEM_HPP
#define SAVE_SYSTEM_HPP

#include "Types.hpp"

// Disk I/O storage functions
void SaveStorageValue(int position, int value);
int LoadStorageValue(int position);

void SaveGameData(int highestScore, const PlayerUpgrades& upgrades);
void LoadGameData(int& highestScore, PlayerUpgrades& upgrades);

ControlMode LoadControlMode();
void SaveControlMode(ControlMode mode);

// Shop prices
int GetStandardUpgradeCost(int currentLvl);
int GetKillMushroomCost(int lvl);

#endif // SAVE_SYSTEM_HPP