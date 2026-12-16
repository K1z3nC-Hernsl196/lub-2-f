#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <ctype.h>
#include <time.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif
#include "floorlog.h"
#include "utils.h"
#include "stats.h"

#define LOGS_DIR       "logs"
#define PATH_LEN       256
#define STAMP_LEN      32
#define HERO_PART_LEN  32
#define TEXT_LEN       64
#define ASCII_LIMIT    128
#define DIR_MODE       0755

// создаёт папку logs (если она уже есть, ошибку игнорируем)
static void make_logs_dir(void) {
#ifdef _WIN32
    _mkdir(LOGS_DIR);
#else
    mkdir(LOGS_DIR, DIR_MODE);
#endif
}

// имя героя для имени файла: только латиница и цифры, остальное станет "_"
static void safe_name(const char* src, char* dst, int size) {
    int i = 0;
    for (; src[i] != '\0' && i < size - 1; i++) {
        unsigned char c = (unsigned char)src[i];
        dst[i] = (c < ASCII_LIMIT && isalnum(c)) ? (char)c : '_';
    }
    dst[i] = '\0';
}

// открывает лог нового этажа: 1 - успех, 0 - не удалось (игра при этом продолжится)
int floorlog_open(FloorLog* l, const char* hero, int floor, int x, int y) {
    char stamp[STAMP_LEN];
    char name[HERO_PART_LEN];
    char path[PATH_LEN];
    char text[TEXT_LEN];

    time_t now = time(NULL);
    strftime(stamp, sizeof(stamp), "%Y%m%d_%H%M%S", localtime(&now));
    safe_name(hero, name, sizeof(name));
    make_logs_dir();
    snprintf(path, sizeof(path), "%s/%s_%s_Floor%d.txt", LOGS_DIR, stamp, name, floor);

    l->file = fopen(path, "w");
    l->start = real_now();
    if (l->file == NULL) {
        return 0;
    }
    snprintf(text, sizeof(text), "Появились на клетке (%d, %d)", x, y);
    floorlog_write(l, text);
    return 1;
}

// строка летописи: время от входа на этаж + текст
void floorlog_write(FloorLog* l, const char* text) {
    if (l->file == NULL) {
        return;
    }
    int sec = seconds_since(l->start);
    fprintf(l->file, "%02d:%02d %s\n", sec / SECONDS_IN_MINUTE, sec % SECONDS_IN_MINUTE, text);
    fflush(l->file);   // записываем сразу, чтобы лог не потерялся
}

void floorlog_close(FloorLog* l) {
    if (l->file != NULL) {
        fclose(l->file);
        l->file = NULL;
    }
}