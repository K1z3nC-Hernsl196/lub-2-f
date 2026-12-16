#ifndef PLAYER_H
#define PLAYER_H
#include "utils.h"   // нужен для типа GameTime
#include "backpack.h"
#include "stats.h"
#define START_HP 100
#define START_STAMINA 50
#define START_GOLD 0
#define MAX_NAME_LEN 32
#define START_ATTACK 5
#define START_DEFENSE 2
#define MIN_ATTACK 1

typedef struct {
    char name[MAX_NAME_LEN];
    int hp;
    int max_hp;
    int stamina;
    int max_stamina;
    int gold;
    int x, y;
    int attack;
    int defense;
    int attack_bonus;    // бонус от фонтана (до конца этажа)
    int defense_bonus;
    Stats stats; 
    long session_start;   // когда началась текущая сессия (в файл не пишется)
    Backpack backpack;
} Player;

Player* create_player(const char* name);
void destroy_player(Player* p);
void print_player(const Player* p, const ItemCatalog* c);
void sleep_player(Player* p, GameTime* t);
void buy_pouch(Player* p);
int player_attack(const Player* p);
int player_defense(const Player* p);
void reset_bonuses(Player* p);
int player_play_time(const Player* p);
#endif