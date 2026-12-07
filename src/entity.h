#ifndef ENTITY_H
#define ENTITY_H
#include "map.h"
#define MONSTER_PERCENT  3         // монстры, % площади
#define HEAL_PERCENT     2         // аптечки, % площади
#define TREE_HP          10
#define ROCK_HP          15
#define MAX_PLACE_TRIES  200       // сколько раз ищем свободную клетку
#define MONSTER_HP       12
#define MONSTER_ATTACK   4
#define MONSTER_DEFENSE  2
#define HEAL_HP          1         // одноразовые объекты
#define FLOOR_GROWTH_PERCENT 20    // рост характеристик за этаж, %
#define ACTION_STAMINA_COST 2      // активное действие
#define SPECIAL_COUNT    2         // фонтан и кристалл на этаже
#define MIN_DAMAGE       1
#define DEFENSE_DIVIDER  2

// типы объектов на карте
typedef enum {
    ENT_TREE,
    ENT_ROCK,
    ENT_HEAL,
    ENT_MONSTER,
    ENT_FOUNTAIN,
    ENT_CRYSTAL
} EntityType;

// один объект на этаже
typedef struct {
    EntityType type;
    char symbol;
    int x, y;
    int hp, max_hp;
    int attack;
    int defense;
    int drop_item_id;
    int is_alive;       // 1 - на карте, 0 - убран
} Entity;

Entity* create_entities(Map* m, const Player* p, int* count);
void destroy_entities(Entity* arr);
Entity* find_entity(Entity* arr, int count, int x, int y);
int hit_resource(Entity* e, Map* m, int damage);
int calc_damage(int attack, int defense);
void remove_entity(Entity* e, Map* m);
#endif