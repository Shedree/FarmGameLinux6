#pragma once
#include "player.h"

void writeDiary(const Player* p, int day, int hour);
void appendAdventureReport(int day, int hour, int floor,
                           int resources, int monsters);