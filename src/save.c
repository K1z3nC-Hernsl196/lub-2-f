#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include "save.h"

#define MAGIC_LEN  32
#define MAX_HOUR   23

// записывает героя в файл: 1 - успех, 0 - не удалось открыть файл
int save_player(const Player* p, const GameTime* t, const char* filename) {
    FILE* f = fopen(filename, "w");
    if (f == NULL) {
        return 0;
    }
    fprintf(f, "%s\n", SAVE_MAGIC);
    fprintf(f, "%s\n", p->name);
    fprintf(f, "%d %d %d %d %d %d %d\n",
        p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold, p->attack, p->defense);
    fprintf(f, "%d %d\n", t->day, t->hour);
    fprintf(f, "%d\n", p->backpack.max_capacity);
    for (int i = 0; i < BACKPACK_SLOTS; i++) {
        fprintf(f, "%d ", p->backpack.slots[i]);
    }
    fprintf(f, "\n");
    const Stats* s = &p->stats;
    fprintf(f, "%d %d %d %d %d %d %d %d %d\n",
        s->steps, s->resources, s->heals, s->monsters, s->max_floor,
        s->max_damage_dealt, s->max_damage_taken, s->best_floor_time,
        player_play_time(p));   // время в игре с учётом текущей сессии
    fclose(f);
    return 1;
}

// читает строку без перевода строки: 1 - успех, 0 - нечего читать
static int read_text(FILE* f, char* buf, int size) {
    if (fgets(buf, size, f) == NULL) {
        return 0;
    }
    buf[strcspn(buf, "\r\n")] = '\0';
    return 1;
}

// читает все данные из файла во временного героя: 1 - формат верный
static int parse_save(FILE* f, Player* p, GameTime* t) {
    char magic[MAGIC_LEN];
    if (!read_text(f, magic, MAGIC_LEN) || strcmp(magic, SAVE_MAGIC) != 0) {
        return 0;
    }
    if (!read_text(f, p->name, MAX_NAME_LEN)) {
        return 0;
    }
    if (fscanf(f, "%d %d %d %d %d %d %d",
        &p->hp, &p->max_hp, &p->stamina, &p->max_stamina,
        &p->gold, &p->attack, &p->defense) != 7) {
        return 0;
    }
    if (fscanf(f, "%d %d", &t->day, &t->hour) != 2) {
        return 0;
    }
    if (fscanf(f, "%d", &p->backpack.max_capacity) != 1) {
        return 0;
    }
    for (int i = 0; i < BACKPACK_SLOTS; i++) {
        if (fscanf(f, "%d", &p->backpack.slots[i]) != 1) {
            return 0;
        }
    }
    Stats* s = &p->stats;
    if (fscanf(f, "%d %d %d %d %d %d %d %d %d",
        &s->steps, &s->resources, &s->heals, &s->monsters, &s->max_floor,
        &s->max_damage_dealt, &s->max_damage_taken, &s->best_floor_time,
        &s->total_play_time) != 9) {
        return 0;
    }
    return 1;
}

// проверка, что числа в файле имеют смысл (защита от правок в блокноте)
static int is_valid(const Player* p, const GameTime* t) {
    if (p->name[0] == '\0') {
        return 0;
    }
    if (p->max_hp <= 0 || p->hp < 0 || p->hp > p->max_hp) {
        return 0;
    }
    if (p->max_stamina <= 0 || p->stamina < 0 || p->stamina > p->max_stamina) {
        return 0;
    }
    if (p->gold < 0 || p->attack < MIN_ATTACK || p->defense < 0) {
        return 0;
    }
    if (t->day < START_DAY || t->hour < 0 || t->hour > MAX_HOUR) {
        return 0;
    }
    if (p->backpack.max_capacity < BASE_CAPACITY) {
        return 0;
    }
    for (int i = 0; i < BACKPACK_SLOTS; i++) {
        if (p->backpack.slots[i] < 0 || p->backpack.slots[i] >= ItemCount) {
            return 0;
        }
    }
    const Stats* s = &p->stats;
    if (s->steps < 0 || s->resources < 0 || s->heals < 0 || s->monsters < 0 ||
        s->max_floor < 0 || s->max_damage_dealt < 0 || s->max_damage_taken < 0 ||
        s->best_floor_time < NO_RECORD || s->total_play_time < 0) {
        return 0;
    }
    return 1;
}

// загружает героя: NULL, если файла нет или он повреждён
Player* load_player(GameTime* t, const char* filename) {
    FILE* f = fopen(filename, "r");
    if (f == NULL) {
        return NULL;
    }
    Player tmp;           // сначала читаем во временного героя на стеке
    GameTime tmp_time;
    int ok = parse_save(f, &tmp, &tmp_time) && is_valid(&tmp, &tmp_time);
    fclose(f);
    if (!ok) {
        return NULL;
    }

    Player* p = create_player(tmp.name);   // память выделяем только для верного файла
    if (p == NULL) {
        return NULL;
    }
    p->hp = tmp.hp;
    p->max_hp = tmp.max_hp;
    p->stamina = tmp.stamina;
    p->max_stamina = tmp.max_stamina;
    p->gold = tmp.gold;
    p->attack = tmp.attack;
    p->defense = tmp.defense;
    p->backpack.max_capacity = tmp.backpack.max_capacity;
    for (int i = 0; i < BACKPACK_SLOTS; i++) {
        p->backpack.slots[i] = tmp.backpack.slots[i];
    }
    backpack_recalc(&p->backpack);   // вес и состояние считаем заново
    p->stats = tmp.stats;
    *t = tmp_time;
    return p;
}