#ifndef STATS_H
#define STATS_H
#define SECONDS_IN_MINUTE 60

#define NO_RECORD (-1)   // рекорд скорости этажа ещё не поставлен

typedef struct {
    int steps;               // шагов в походах
    int resources;           // добыто деревьев и камней
    int heals;               // собрано аптечек
    int monsters;            // побеждено монстров
    int max_floor;           // рекорд глубины
    int max_damage_dealt;    // максимальный нанесённый урон за удар
    int max_damage_taken;    // максимальный полученный урон за удар
    int best_floor_time;     // рекорд скорости этажа, секунды (NO_RECORD, если нет)
    int total_play_time;     // всего реального времени в игре, секунды
} Stats;

void stats_init(Stats* s);
void stats_record_max(int* record, int value);
void stats_record_best_time(int* record, int seconds);
void stats_print(const Stats* s, int play_seconds);
#endif