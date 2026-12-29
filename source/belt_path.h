
#ifndef BELT_PATH_H
#define BELT_PATH_H

#include "belt.h"
#include "factory.h"

#define MAX_BELT_PATH_LENGTH 256

typedef struct {
    WorldPosition cells[MAX_BELT_PATH_LENGTH];
    unsigned short length;
    unsigned char valid;
} BeltPath;

void beltPathInit(BeltPath *path);

int beltPathAddCell(
    BeltPath *path,
    int x,
    int y
);

int beltPathValidate(
    const BeltPath *path,
    const BeltSystem *belt,
    const Factory *factory
);

void beltPathClear(BeltPath *path);

#endif
