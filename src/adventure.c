#include <stdio.h>      
#include "adventure.h"  
#include "map.h"        
#include "entity.h"

#define STEP_STAMINA_COST   1    // шаг по карте
#define FLOOR_STAMINA_COST  5    // переход на новый этаж
#define FLOOR_TIME_COST     1    // часов на переход
#define GOLD_BASE_REWARD    10   // базовый множитель награды
#define GOLD_LOSS_DIVIDER   2    // при обмороке теряем 1/2 золота
#define STEP_STAMINA_OVERLOAD 3  // шаг при перегрузе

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
void start_adventure(Player* player, GameTime* time) {
    // сначала проверяем, может ли игрок отправиться в приключение.
    if (!can_start(player, time)) {
        return;
    }
    // Создаём первую карту подземелья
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
    printf("Объектов на этаже: %d\n", entity_count);   // временно, для проверки
    printf("\n=== ПОДЗЕМЕЛЬЕ ===\n");
    while (1) {
        print_hud(player, map, time);
        print_map(map, player->x, player->y);
        printf("\nW/A/S/D - движение, Q - домой (только на лестнице U): ");
        //переменная для хранения нажатой пользователем клавиши
        char direction;
        // считываем один символ с клавиатуры
        int r = scanf(" %c", &direction);
        // проверяем, не достигнут ли конец входного потока
        if (r == EOF) {
            break;
        }
        clear_input();

        // если ввод какой то нетакой, начинаем следующую итерацию цикла
        if (r != 1) {
            continue;
        }

        if (direction == 'Q' || direction == 'q') {
            if (map->cells[player->y][player->x] == CELL_UP) {
                printf("Вы вернулись домой с золотом: %d\n", player->gold);
                break;
            }
            printf("Домой можно уйти только с лестницы U!\n");
            continue;
        }
        if (direction == 'I' || direction == 'i') { //
            print_entities(entities, entity_count); //
            continue;                               //
        }                                           //
        if (!move_player(map, player, direction)) {
            printf("Туда пройти нельзя!\n");
            continue;
        }

        // если игрок успешно переместился, уменьшаем его выносливость на стоимость одного шага
        spend_stamina(player, step_cost(player));

        if (map->cells[player->y][player->x] == CELL_DOWN) {

            // если игрок наступил на лестницу вниз, вызываем функцию перехода на следующий этаж
            if (!descend(&map, player, time, &entities, &entity_count)) {
                printf("Не удалось создать этаж!\n");
                return;
            }
        }

        // если игрок устал или наступила ночь вызываем функцию обработки обморока
        if (is_exhausted(player, time)) {
            faint(player);
            break;
        }
    }
    destroy_entities(entities);
    //освобождаем память карты
    destroy_map(map);
}