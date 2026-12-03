#include "entity.h"
#include "map.h"
#include <stdlib.h>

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
//дерево или камень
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
    int total = count_resources(m) + monsters + heals;

    Entity* arr = malloc(sizeof(Entity) * total);
    if (arr == NULL) {
        return NULL;
    }
    int n = 0;
    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) {
            if (m->cells[y][x] == CELL_TREE) {
                //место в масиве, тип сущ, тип клетки, коорд, нач кол-во здоровья дерева и ресурс который ыпадает из дерева
                set_resource(&arr[n], ENT_TREE, CELL_TREE, x, y, TREE_HP, Wood);
                n++;
            }
            else if (m->cells[y][x] == CELL_ROCK) {
                set_resource(&arr[n], ENT_ROCK, CELL_ROCK, x, y, ROCK_HP, Stone);
                n++;
            }
        }
    }
    for (int i = 0; i < monsters; i++) {
        n += place_one(m, p, &arr[n], ENT_MONSTER, CELL_MONSTER,
            MONSTER_HP, MONSTER_ATTACK, MONSTER_DEFENSE, Fish);
    }
    for (int i = 0; i < heals; i++) {
        n += place_one(m, p, &arr[n], ENT_HEAL, CELL_HEAL,
            HEAL_HP, 0, 0, Empty);
    }
    // передаём наружу количество найденных и записанных объектов
    *count = n;
}