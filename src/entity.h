#ifndef ENTITY_H
#define ENTITY_H
#include "map.h"
#define MONSTER_PERCENT  3         // монстры
#define HEAL_PERCENT     2         // аптечки
#define TREE_HP          10
#define ROCK_HP          15
#define MAX_PLACE_TRIES  200       // сколько раз ищем свободную клетку
#define MONSTER_HP       12
#define MONSTER_ATTACK   4
#define MONSTER_DEFENSE  2
#define HEAL_HP          1        // аптечка одноразовая
#define FLOOR_GROWTH_PERCENT 20   // рост характеристик за каждый этаж, %
#define ACTION_STAMINA_COST 2     // активное действие тратит 2 выносливости

// типы объектов на карте
typedef enum {
    ENT_TREE,
    ENT_ROCK,
    ENT_HEAL,
    ENT_MONSTER
} EntityType;

// один объект на этаже
typedef struct {
    EntityType type;    // что это за объект
    char symbol;        // как рисуется на карте: T, R, + или M
    int x, y;           
    int hp, max_hp;     // прочность/здоровье
    int attack;         // урон (у деревьев и камней 0)
    int defense;        // защита
    int drop_item_id;   // номер предмета, который выпадет
    int is_alive;       // 1 - на карте, 0 - срублен или убит
} Entity;

Entity* create_entities(Map* m, const Player* p, int* count);
void destroy_entities(Entity* arr);
void print_entities(const Entity* arr, int count);
Entity* find_entity(Entity* arr, int count, int x, int y);
int hit_resource(Entity* e, Map* m, int damage);
#endif