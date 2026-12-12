#include "stats.h"
#include <stdio.h>

// обнуляет статистику (при создании нового героя)
void stats_init(Stats* s) {
    s->steps = 0;
    s->resources = 0;
    s->heals = 0;
    s->monsters = 0;
    s->max_floor = 0;
    s->max_damage_dealt = 0;
    s->max_damage_taken = 0;
    s->best_floor_time = NO_RECORD;
    s->total_play_time = 0;
}

// если новое значение больше рекорда, обновляет рекорд
void stats_record_max(int* record, int value) {
    if (value > *record) {
        *record = value;
    }
}
// рекорд скорости - меньше значит лучше
void stats_record_best_time(int* record, int seconds) {
    if (*record == NO_RECORD || seconds < *record) {
        *record = seconds;
    }
}

// красивый вывод всей статистики
void stats_print(const Stats* s, int play_seconds) {
    printf("\n=== СТАТИСТИКА ===\n");
    printf("Шагов сделано: %d\n", s->steps);
    printf("Добыто ресурсов: %d\n", s->resources);
    printf("Собрано аптечек: %d\n", s->heals);
    printf("Побеждено монстров: %d\n", s->monsters);
    printf("Максимальный этаж: %d\n", s->max_floor);
    printf("Макс. нанесённый урон за удар: %d\n", s->max_damage_dealt);
    printf("Макс. полученный урон за удар: %d\n", s->max_damage_taken);
    if (s->best_floor_time == NO_RECORD) {
        printf("Рекорд скорости этажа: пока нет\n");
    }
    else {
        printf("Рекорд скорости этажа: %d сек.\n", s->best_floor_time);
    }
    printf("Время в игре: %d мин %d сек\n",
        play_seconds / SECONDS_IN_MINUTE, play_seconds % SECONDS_IN_MINUTE);
}