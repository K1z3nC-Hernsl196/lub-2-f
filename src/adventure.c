#include <stdio.h>
#include <stdlib.h>
#include "adventure.h"
#include "map.h"
#include "entity.h"
#include "files.h"
#include "floorlog.h"
#define STEP_STAMINA_COST      1    // шаг по карте
#define FLOOR_STAMINA_COST     5    // переход на новый этаж
#define FLOOR_TIME_COST        1    // часов на переход
#define GOLD_BASE_REWARD       10   // базовый множитель награды
#define GOLD_LOSS_DIVIDER      2    // при обмороке теряем 1/2 золота
#define STEP_STAMINA_OVERLOAD  3    // шаг при перегрузе
#define EVENT_LEN              128  // длина строки "Последнее событие"
#define EVENT_START            "Поход начался"
#define HEAL_AMOUNT            20   // сколько даёт целебный куст
#define MONSTER_GOLD           15   // награда за монстра (умножается на этаж)
#define TROPHY_CHANCE          30   // шанс трофея, %
#define FOUNTAIN_BONUS         3    // сила эффекта фонтана
#define CRYSTAL_MAXHP_PERCENT  10   // кристалл: +10% к max_hp
#define CRYSTAL_HP_DIVIDER     2    // кристалл: отнимает половину HP

// случайные эффекты фонтана
typedef enum {
    FX_ATTACK_UP,
    FX_DEFENSE_UP,
    FX_ATTACK_DOWN,
    FX_DEFENSE_DOWN,
    FX_COUNT
} FountainEffect;

// статистика похода для отчёта в дневник
typedef struct {
    int day;
    int resources;
    int monsters;
} RunStats;

// проверка возможности начать приключение
static int can_start(const Player* p, const GameTime* t) {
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

// строка состояния
static void print_hud(const Player* p, const Map* m, const GameTime* t) {
    printf("\nHP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Время: %02d:00 | Вес: %d/%d (%s)\n",
        p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold,
        m->floor, t->hour,
        p->backpack.total_weight, p->backpack.max_capacity,
        load_state_name(p->backpack.state));
    printf("Атака: %d | Защита: %d\n", player_attack(p), player_defense(p));
}

// уменьшение выносливости (не ниже нуля)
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

// закончились силы, здоровье или наступила ночь
static int is_exhausted(const Player* p, const GameTime* t) {
    return p->hp <= 0 || p->stamina <= 0 || hours_until_night(t) == 0;
}

// обморок: спасатели забирают половину золота, герой просыпается дома утром
static void faint(Player* p, GameTime* t) {
    p->gold -= p->gold / GOLD_LOSS_DIVIDER;
    printf("\nГерой падает без сил! Спасатели доставили его домой и забрали половину золота.\n");
    printf("Золото теперь: %d\n", p->gold);
    sleep_player(p, t);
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
// куда смотрит ход: для строки в логе
static const char* direction_name(int dx, int dy) {
    if (dy < 0) {
        return "север";
    }
    if (dy > 0) {
        return "юг";
    }
    if (dx < 0) {
        return "запад";
    }
    return "восток";
}
// переход на следующий этаж: новая карта и новый массив сущностей
int descend(Map** map, Player* p, GameTime* t, Entity** entities, int* count, long* floor_start, FloorLog* flog) {
    int next_floor = (*map)->floor + 1;
    floorlog_write(flog, "Переход на следующий уровень");
    floorlog_close(flog);
    stats_record_best_time(&p->stats.best_floor_time, seconds_since(*floor_start));
    *floor_start = real_now();   // секундомер нового этажа
    destroy_entities(*entities);
    destroy_map(*map);

    *map = create_map(next_floor, p);
    if (*map == NULL) {
        return 0;
    }
    *entities = create_entities(*map, p, count);
    if (*entities == NULL) {
        return 0;
    }
    floorlog_open(flog, p->name, next_floor, p->x, p->y);   // лог нового этажа
    reset_bonuses(p);   // эффекты фонтана действуют до конца этажа
    stats_record_max(&p->stats.max_floor, next_floor);

    spend_stamina(p, FLOOR_STAMINA_COST);
    advance_time(t, FLOOR_TIME_COST);
    p->gold += GOLD_BASE_REWARD * next_floor;
    printf("Вы спустились на этаж %d! Награда: %d золота.\n",
        next_floor, GOLD_BASE_REWARD * next_floor);
    return 1;
}

// случайный эффект фонтана
static void apply_fountain(Player* p, char* event) {
    switch (rand() % FX_COUNT) {
    case FX_ATTACK_UP:
        p->attack_bonus += FOUNTAIN_BONUS;
        snprintf(event, EVENT_LEN, "Фонтан: +%d к атаке до конца этажа", FOUNTAIN_BONUS);
        break;
    case FX_DEFENSE_UP:
        p->defense_bonus += FOUNTAIN_BONUS;
        snprintf(event, EVENT_LEN, "Фонтан: +%d к защите до конца этажа", FOUNTAIN_BONUS);
        break;
    case FX_ATTACK_DOWN:
        p->attack_bonus -= FOUNTAIN_BONUS;
        snprintf(event, EVENT_LEN, "Фонтан: -%d к атаке до конца этажа", FOUNTAIN_BONUS);
        break;
    default:
        p->defense_bonus -= FOUNTAIN_BONUS;
        snprintf(event, EVENT_LEN, "Фонтан: -%d к защите до конца этажа", FOUNTAIN_BONUS);
        break;
    }
}

// аптечка, фонтан, кристалл: объект исчезает, герой встаёт на его клетку
static void act_pickup(Player* p, Map* m, Entity* t, char* event) {
    remove_entity(t, m);
    p->x = t->x;
    p->y = t->y;
    if (t->type == ENT_HEAL) {
        p->stats.heals++;
        p->hp += HEAL_AMOUNT;
        if (p->hp > p->max_hp) {
            p->hp = p->max_hp;
        }
        p->stamina += HEAL_AMOUNT;
        if (p->stamina > p->max_stamina) {
            p->stamina = p->max_stamina;
        }
        snprintf(event, EVENT_LEN, "Целебный куст: +%d HP и выносливости", HEAL_AMOUNT);
    }
    else if (t->type == ENT_FOUNTAIN) {
        apply_fountain(p, event);
    }
    else {
        p->hp -= p->hp / CRYSTAL_HP_DIVIDER;
        p->max_hp += p->max_hp * CRYSTAL_MAXHP_PERCENT / PERCENT_FULL;
        snprintf(event, EVENT_LEN, "Кристалл крови: HP упало вдвое, максимум HP вырос до %d", p->max_hp);
    }
}

// удар по дереву или камню
static void act_resource(Player* p, Map* m, Entity* t, const ItemCatalog* c,
    RunStats* st, char* event) {
    int dmg = player_attack(p);
    stats_record_max(&p->stats.max_damage_dealt, dmg);
    if (!hit_resource(t, m, dmg)) {
        snprintf(event, EVENT_LEN, "Вы ударили %c на %d, осталось %d", t->symbol, dmg, t->hp);
        return;
    }
    st->resources++;
    p->stats.resources++;
    if (backpack_add(&p->backpack, t->drop_item_id)) {
        snprintf(event, EVENT_LEN, "Вы разрушили объект и получили: %s!",
            item_name(c, t->drop_item_id));
    }
    else {
        snprintf(event, EVENT_LEN, "Рюкзак полон! Ресурс пропал");
    }
}

// один обмен ударами с монстром
static void act_fight(Player* p, Map* m, Entity* t, const ItemCatalog* c,
    RunStats* st, char* event) {
    int dmg = calc_damage(player_attack(p), t->defense);
    stats_record_max(&p->stats.max_damage_dealt, dmg);
    t->hp -= dmg;
    if (t->hp <= 0) {
        remove_entity(t, m);
        st->monsters++;
        p->stats.monsters++;
        int gold = MONSTER_GOLD * m->floor;
        p->gold += gold;
        if (rand() % PERCENT_FULL < TROPHY_CHANCE && backpack_add(&p->backpack, t->drop_item_id)) {
            snprintf(event, EVENT_LEN, "Монстр повержен! +%d золота и трофей: %s",
                gold, item_name(c, t->drop_item_id));
        }
        else {
            snprintf(event, EVENT_LEN, "Монстр повержен! +%d золота", gold);
        }
        return;
    }
    int back = calc_damage(t->attack, player_defense(p));
    stats_record_max(&p->stats.max_damage_taken, back);
    p->hp -= back;
    if (p->hp < 0) {
        p->hp = 0;
    }
    snprintf(event, EVENT_LEN, "Вы нанесли %d (у монстра осталось %d), монстр ударил на %d",
        dmg, t->hp, back);
}

// взаимодействие с объектом вместо шага
static void interact(Player* p, Map* m, Entity* t, const ItemCatalog* c,
    RunStats* st, char* event) {
    spend_stamina(p, ACTION_STAMINA_COST);
    switch (t->type) {
    case ENT_TREE:
    case ENT_ROCK:
        act_resource(p, m, t, c, st, event);
        break;
    case ENT_MONSTER:
        act_fight(p, m, t, c, st, event);
        break;
    default:   // аптечка, фонтан, кристалл
        act_pickup(p, m, t, event);
        break;
    }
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

    char event[EVENT_LEN] = EVENT_START;
    int need_clear = 1;   // 0 - не стирать экран, чтобы прочитать сообщения
    RunStats stats = { time->day, 0, 0 };
    stats_record_max(&player->stats.max_floor, map->floor);
        long floor_start = real_now();   // секундомер первого этажа
        FloorLog flog;
        floorlog_open(&flog, player->name, map->floor, player->x, player->y);
    while (1) {
        // отрисовка
        render(player, map, time, event, need_clear);
        need_clear = 1;
        stats.day = time->day;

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
                floorlog_write(&flog, "Вернулись домой по лестнице U");
                break;
            }
            snprintf(event, sizeof(event), "Домой можно уйти только с лестницы U!");
            continue;
        }

        // обновление: сначала проверяем, есть ли объект в целевой клетке
        int dx, dy;
        if (direction_delta(direction, &dx, &dy)) {
            Entity* target = find_entity(entities, entity_count, player->x + dx, player->y + dy);
            if (target != NULL) {
                interact(player, map, target, catalog, &stats, event);
                floorlog_write(&flog, event);
                if (is_exhausted(player, time)) {
                    printf("\n%s\n", event);
                    floorlog_write(&flog, "Герой потерял сознание");
                    faint(player, time);
                    break;
                }
                continue;
            }
        }

        // обычный шаг
        int old_x = player->x;
        int old_y = player->y;
        if (!move_player(map, player, direction)) {
            snprintf(event, sizeof(event), "Туда пройти нельзя!");
            continue;
        }
        spend_stamina(player, step_cost(player));
        player->stats.steps++;
        if (abs(player->x - old_x) + abs(player->y - old_y) > 1) {
            snprintf(event, sizeof(event), "Вы проскользили по льду");
        }
        else {
            snprintf(event, sizeof(event), "Вы сделали шаг");
        }
        char step_text[EVENT_LEN];
        snprintf(step_text, sizeof(step_text), "%s на %s",
            (abs(player->x - old_x) + abs(player->y - old_y) > 1) ? "Проскользили" : "Шаг",
            direction_name(dx, dy));
        floorlog_write(&flog, step_text);

        if (map->cells[player->y][player->x] == CELL_DOWN) {
            if (!descend(&map, player, time, &entities, &entity_count, &floor_start, &flog)) {
                printf("Не удалось создать этаж!\n");
                return;
            }
            snprintf(event, sizeof(event), "Вы спустились на этаж %d!", map->floor);
            need_clear = 0;   // сообщения об освобождении памяти должны остаться на экране
        }

        if (is_exhausted(player, time)) {
            printf("\n%s\n", event);
            floorlog_write(&flog, "Герой потерял сознание");
            faint(player, time);
            break;
        }
    }
    write_adventure_report(player, stats.day, map->floor, stats.resources, stats.monsters);
    reset_bonuses(player);
    floorlog_close(&flog);
    destroy_entities(entities);
    destroy_map(map);
}