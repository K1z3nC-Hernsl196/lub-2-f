#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "player.h"
#include "utils.h"

Player* create_player(const char* name) { //выделяем память под Player и возвр. его адрес
    Player* p = malloc(sizeof(Player));
    if (p == NULL) { //проверка на выделение памяти
        return NULL;
    }
    strncpy(p->name, name, MAX_NAME_LEN - 1);
    p->name[MAX_NAME_LEN - 1] = '\0'; //в последнюю клетку ложим символ конца строки
    p->hp = START_HP;
    p->max_hp = START_HP;
    p->stamina = START_STAMINA;
    p->max_stamina = START_STAMINA;
    p->gold = START_GOLD;
    p->x = 0;
    p->y = 0;
    p->attack = START_ATTACK;
    p->defense = START_DEFENSE;
    p->attack_bonus = 0;
    p->defense_bonus = 0;
    stats_init(&p->stats);
    p->session_start = real_now();
    backpack_init(&p->backpack);
    return p;
}

void destroy_player(Player* p) {
    if (p == NULL) {
        return;
    }
    stats_print(&p->stats, player_play_time(p));
    printf("Память структуры по адресу %p освобождена\n", (void*)p);
    free(p);
}

void print_player(const Player* p, const ItemCatalog* c) {
    printf("\n=== КАРТОЧКА ПЕРСОНАЖА ===\n");
    printf("Имя: %s\n", p->name);
    printf("HP: %d/%d\n", p->hp, p->max_hp);
    printf("Атака: %d, Защита: %d\n", p->attack, p->defense);
    printf("Выносливость: %d/%d\n", p->stamina, p->max_stamina);
    printf("Золото: %d\n", p->gold);
    printf("Рюкзак:\n");
    backpack_print(&p->backpack, c);
}

void sleep_player(Player* p, GameTime* t) {
    t->day++;
    t->hour = MORNING_HOUR;
    p->hp = p->max_hp;
    p->stamina = p->max_stamina;
    printf("Вы выспались. Новый день: %d, %02d:00. HP и выносливость восстановлены.\n", t->day, t->hour);
}

// покупка подсумка
void buy_pouch(Player* p) {

    if (p->gold < POUCH_COST) {
        printf("Не хватает золота: подсумок стоит %d, у вас %d.\n",
            POUCH_COST, p->gold);
        return;
    }
    p->gold -= POUCH_COST;

    backpack_add_capacity(&p->backpack, POUCH_CAPACITY);

    printf("Подсумок куплен! Грузоподъёмность: %d. Золото: %d.\n",
        p->backpack.max_capacity, p->gold);
}
// атака и защита с учётом бонуса фонтана
int player_attack(const Player* p) {
    int a = p->attack + p->attack_bonus;
    return a < MIN_ATTACK ? MIN_ATTACK : a;
}
int player_defense(const Player* p) {
    int d = p->defense + p->defense_bonus;
    return d < 0 ? 0 : d;
}
void reset_bonuses(Player* p) {
    p->attack_bonus = 0;
    p->defense_bonus = 0;
}
// всего секунд в игре. прошлые сессии + текущая
int player_play_time(const Player* p) {
    return p->stats.total_play_time + seconds_since(p->session_start);
}
