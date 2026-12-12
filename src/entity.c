#include "entity.h"
#include "map.h"
#include <stdlib.h>
#include <stdio.h>

// сколько на карте деревьев и камней
static int count_resources(const Map* m) {
    int count = 0;
    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) {
            if (m->cells[y][x] == CELL_TREE || m->cells[y][x] == CELL_ROCK) {
                count++;
            }
        }
    }
    return count;
}

// характеристика с учётом этажа: этаж 1 - база, дальше +20% за этаж
static int scaled(int base, int floor) {
    return base * (PERCENT_FULL + FLOOR_GROWTH_PERCENT * (floor - 1)) / PERCENT_FULL;
}

// заполняет "анкету" объекта
static void set_resource(Entity* e, EntityType type, char symbol,
    int x, int y, int hp, int drop) {
    e->type = type;
    e->symbol = symbol;
    e->x = x;
    e->y = y;
    e->hp = hp;
    e->max_hp = hp;
    e->attack = 0;
    e->defense = 0;
    e->drop_item_id = drop;
    e->is_alive = 1;
}

// ставит объект на случайную свободную клетку
static int place_one(Map* m, const Player* p, Entity* e, EntityType type, char symbol,
    int hp, int attack, int defense, int drop) {
    for (int i = 0; i < MAX_PLACE_TRIES; i++) {
        int x = rand() % (m->width - 2) + 1;
        int y = rand() % (m->height - 2) + 1;
        if (m->cells[y][x] == CELL_FLOOR && !(x == p->x && y == p->y)) {
            m->cells[y][x] = symbol;
            set_resource(e, type, symbol, x, y, hp, drop);
            e->attack = attack;
            e->defense = defense;
            return 1;
        }
    }
    return 0;
}

Entity* create_entities(Map* m, const Player* p, int* count) {
    int area = m->width * m->height;
    int monsters = area * MONSTER_PERCENT / PERCENT_FULL;
    int heals = area * HEAL_PERCENT / PERCENT_FULL;
    int total = count_resources(m) + monsters + heals + SPECIAL_COUNT;

    Entity* arr = malloc(sizeof(Entity) * total);
    if (arr == NULL) {
        return NULL;
    }
    int n = 0;
    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) {
            if (m->cells[y][x] == CELL_TREE) {
                set_resource(&arr[n], ENT_TREE, CELL_TREE, x, y, scaled(TREE_HP, m->floor), Wood);
                n++;
            }
            else if (m->cells[y][x] == CELL_ROCK) {
                set_resource(&arr[n], ENT_ROCK, CELL_ROCK, x, y, scaled(ROCK_HP, m->floor), Stone);
                n++;
            }
        }
    }
    for (int i = 0; i < monsters; i++) {
        n += place_one(m, p, &arr[n], ENT_MONSTER, CELL_MONSTER,
            scaled(MONSTER_HP, m->floor), scaled(MONSTER_ATTACK, m->floor),
            scaled(MONSTER_DEFENSE, m->floor), Fish);
    }
    for (int i = 0; i < heals; i++) {
        n += place_one(m, p, &arr[n], ENT_HEAL, CELL_HEAL, HEAL_HP, 0, 0, Empty);
    }
    // вариант 2: по одному фонтану и кристаллу на этаж
    n += place_one(m, p, &arr[n], ENT_FOUNTAIN, CELL_FOUNTAIN, HEAL_HP, 0, 0, Empty);
    n += place_one(m, p, &arr[n], ENT_CRYSTAL, CELL_CRYSTAL, HEAL_HP, 0, 0, Empty);

    *count = n;
    return arr;
}

void destroy_entities(Entity* arr) {
    if (arr == NULL) {
        return;
    }
    printf("Память массива сущностей по адресу %p освобождена\n", (void*)arr);
    free(arr);
}

// ищет живой объект в клетке (x, y)
Entity* find_entity(Entity* arr, int count, int x, int y) {
    for (int i = 0; i < count; i++) {
        if (arr[i].is_alive && arr[i].x == x && arr[i].y == y) {
            return &arr[i];
        }
    }
    return NULL;
}

// убирает объект с карты и помечает его в массиве
void remove_entity(Entity* e, Map* m) {
    e->is_alive = 0;
    m->cells[e->y][e->x] = CELL_FLOOR;
}

// удар по дереву или камню: 1 - объект разрушен, 0 - ещё стоит
int hit_resource(Entity* e, Map* m, int damage) {
    e->hp -= damage;
    if (e->hp > 0) {
        return 0;
    }
    remove_entity(e, m);
    return 1;
}

// урон = атака - защита/2, но не меньше 1
int calc_damage(int attack, int defense) {
    int d = attack - defense / DEFENSE_DIVIDER;
    return d < MIN_DAMAGE ? MIN_DAMAGE : d;
}