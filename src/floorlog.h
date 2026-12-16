#ifndef FLOORLOG_H
#define FLOORLOG_H
#include <stdio.h>

typedef struct {
    FILE* file;    // NULL, если лог не открыт
    long start;    // реальное время входа на этаж
} FloorLog;

int floorlog_open(FloorLog* l, const char* hero, int floor, int x, int y);
void floorlog_write(FloorLog* l, const char* text);
void floorlog_close(FloorLog* l);

#endif