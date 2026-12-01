#ifndef ENTITY_H
#define ENTITY_H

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

#endif