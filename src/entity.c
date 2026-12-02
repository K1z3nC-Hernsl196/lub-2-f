#include "entity.h"
#include "map.h"
#include <stdlib.h>

// сколько на карте деревьев и камней
static int count_resources(const Map* m) {
	int count = 0;
	for (int y = 0; y < m->height; y++) {
		for (int x = 0; x < m->width; x++) {
			if (m->cells[y][x] == CELL_TREE || m->cells[y][x] == CELL_ROCK) {
				count++;
			}
		}
	}
	return count;
}

Entity* create_entities(Map* m, int* count) {
    int area = m->width * m->height;
    int monsters = area * MONSTER_PERCENT / PERCENT_FULL;
    int heals = area * HEAL_PERCENT / PERCENT_FULL;
    int total = count_resources(m) + monsters + heals;

    Entity* arr = malloc(sizeof(Entity) * total);
    if (arr == NULL) {
        return NULL;
    }
    *count = 0;   // пока ни одного объекта не добавили
    return arr;
}