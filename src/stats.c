#include "stats.h"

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