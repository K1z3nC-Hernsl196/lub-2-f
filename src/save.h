#ifndef SAVE_H
#define SAVE_H
#include "player.h"
#include "utils.h"

#define SAVE_FILE   "save.txt"
#define SAVE_MAGIC  "FARMER_SAVE_V1"

int save_player(const Player* p, const GameTime* t, const char* filename);
Player* load_player(GameTime* t, const char* filename);

#endif