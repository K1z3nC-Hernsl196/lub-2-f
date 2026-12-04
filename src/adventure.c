#include <stdio.h>      
#include "adventure.h"  
#include "map.h"        
#include "entity.h"
#include <stdlib.h>

#define STEP_STAMINA_COST   1    // шаг по карте
#define FLOOR_STAMINA_COST  5    // переход на новый этаж
#define FLOOR_TIME_COST     1    // часов на переход
#define GOLD_BASE_REWARD    10   // базовый множитель награды
#define GOLD_LOSS_DIVIDER   2    // при обмороке теряем 1/2 золота
#define STEP_STAMINA_OVERLOAD 3  // шаг при перегрузе
#define EVENT_LEN    128                    // длина строки "Последнее событие"
#define EVENT_START  "Поход начался"

// функция проверки возможности начать приключение
static int can_start(const Player* p, const GameTime* t) {
    //проверем выносливость и не наступила ли носчь
    if (p->stamina <= 0) {
        printf("Больше нет сил идти. Нужно поспать!\n");
        return 0;
    }
    if (hours_until_night(t) == 0) {
        printf("Ночью слишком опасно. Нужно поспать!\n");
        return 0;
    }
    return 1;
}


// функция для вывода текущего состояния игрока и игрового времени
// const только считывает данные, но не меняет их
static void print_hud(const Player* p, const Map* m, const GameTime* t) {
    printf("\nHP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Время: %02d:00 | Вес: %d/%d (%s)\n",
        p->hp,
        p->max_hp,
        p->stamina,
        p->max_stamina,
        p->gold,
        m->floor,
        t->hour,
        p->backpack.total_weight,
        p->backpack.max_capacity,
        load_state_name(p->backpack.state));
}

// функция для уменьшения выносливости игрока
// принимает указатель Player и количество выносливости которое нужно потратить
static void spend_stamina(Player* p, int amount) {
    p->stamina -= amount;
    if (p->stamina < 0) {
        p->stamina = 0;
    }
}
// стоимость шага зависит от загрузки рюкзака
static int step_cost(const Player* p) {
    if (p->backpack.state == LOAD_OVERLOAD) {
        return STEP_STAMINA_OVERLOAD;
    }
    return STEP_STAMINA_COST;
}

// функция проверки: закончились силы или наступила ночь
static int is_exhausted(const Player* p, const GameTime* t) {
    return p->stamina <= 0 || hours_until_night(t) == 0;
}


// функция обработки обморока игрока она принимает указатель на структуру игрока
static void faint(Player* p) {
    p->gold -= p->gold / GOLD_LOSS_DIVIDER;
    printf("\nГерой падает без сил! Спасатели помогли, но взяли кое что взамен..\n");
    printf("Золото теперь: %d\n", p->gold);
}

// фаза отрисовки: HUD, последнее событие, карта
static void render(const Player* p, const Map* m, const GameTime* t,
    const char* event, int clear) {
    if (clear) {
        clear_screen();
    }
    print_hud(p, m, t);
    printf("Последнее событие: %s\n", event);
    print_map(m, p->x, p->y);
    printf("\nW/A/S/D - движение, Q - домой (только на лестнице U): ");
}

// функция перехода на следующий этаж подземелья
// принимает указатель на указатель карты, указатель на игрока и указатель на игровое время.
static int descend(Map** map, Player* p, GameTime* t, Entity** entities, int* count) {
    int next_floor = (*map)->floor + 1;

    destroy_entities(*entities);   // объекты старого этажа
    destroy_map(*map);

    *map = create_map(next_floor, p);
    if (*map == NULL) {
        return 0;
    }
    *entities = create_entities(*map, p, count);
    if (*entities == NULL) {
        return 0;
    }

    spend_stamina(p, FLOOR_STAMINA_COST);
    advance_time(t, FLOOR_TIME_COST);
    p->gold += GOLD_BASE_REWARD * next_floor;
    printf("Вы спустились на этаж %d! Награда: %d золота.\n",
        next_floor, GOLD_BASE_REWARD * next_floor);
    return 1;
}


// основная функция запуска приключения
void start_adventure(Player* player, GameTime* time, const ItemCatalog* catalog) {
    if (!can_start(player, time)) {
        return;
    }
    Map* map = create_map(1, player);
    if (map == NULL) {
        printf("Не удалось создать карту!\n");
        return;
    }
    int entity_count = 0;
    Entity* entities = create_entities(map, player, &entity_count);
    if (entities == NULL) {
        printf("Не удалось создать объекты!\n");
        destroy_map(map);
        return;
    }

    char event[EVENT_LEN] = EVENT_START;   // строка "Последнее событие"
    int need_clear = 1;                    // 0 - не стирать экран, чтобы прочитать сообщения

    while (1) {
        render(player, map, time, event, need_clear);
        need_clear = 1;

        // ввод
        char direction;
        int r = scanf(" %c", &direction);
        if (r == EOF) {
            break;
        }
        clear_input();
        if (r != 1) {
            continue;
        }

        if (direction == 'Q' || direction == 'q') {
            if (map->cells[player->y][player->x] == CELL_UP) {
                printf("Вы вернулись домой с золотом: %d\n", player->gold);
                break;
            }
            snprintf(event, sizeof(event), "Домой можно уйти только с лестницы U!");
            continue;
        }
        if (direction == 'I' || direction == 'i') {   // временно, для проверки
            print_entities(entities, entity_count);
            need_clear = 0;
            continue;
        }


        int dx, dy;
        if (direction_delta(direction, &dx, &dy)) {
            Entity* target = find_entity(entities, entity_count, player->x + dx, player->y + dy);
            if (target != NULL) {
                if (target->type == ENT_TREE || target->type == ENT_ROCK) {
                    spend_stamina(player, ACTION_STAMINA_COST);
                    if (hit_resource(target, map, player->attack)) {
                        if (backpack_add(&player->backpack, target->drop_item_id)) {
                            snprintf(event, sizeof(event), "Вы разрушили объект и получили: %s!",
                                item_name(catalog, target->drop_item_id));
                        }
                        else {
                            snprintf(event, sizeof(event), "Рюкзак полон! Ресурс пропал");
                        }
                    }
                    else {
                        snprintf(event, sizeof(event), "Вы ударили %c на %d, осталось %d",
                            target->symbol, player->attack, target->hp);
                    }
                }
                else {
                    snprintf(event, sizeof(event), "Перед вами: %c, hp=%d/%d",
                        target->symbol, target->hp, target->max_hp);
                }
                if (is_exhausted(player, time)) {
                    faint(player);
                    break;
                }
                continue;
            }
        }
        // обновление
        int old_x = player->x;
        int old_y = player->y;
        if (!move_player(map, player, direction)) {
            snprintf(event, sizeof(event), "Туда пройти нельзя!");
            continue;
        }
        spend_stamina(player, step_cost(player));
        if (abs(player->x - old_x) + abs(player->y - old_y) > 1) {
            snprintf(event, sizeof(event), "Вы проскользили по льду");
        }
        else {
            snprintf(event, sizeof(event), "Вы сделали шаг");
        }

        if (map->cells[player->y][player->x] == CELL_DOWN) {
            if (!descend(&map, player, time, &entities, &entity_count)) {
                printf("Не удалось создать этаж!\n");
                return;
            }
            snprintf(event, sizeof(event), "Вы спустились на этаж %d!", map->floor);
            need_clear = 0;
        }

        if (is_exhausted(player, time)) {
            faint(player);
            break;
        }
    }
    destroy_entities(entities);
    destroy_map(map);
}