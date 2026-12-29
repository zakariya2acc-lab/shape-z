
#ifndef CUTTER_H
#define CUTTER_H

#include "factory.h"
#include "belt.h"
#include "item_pool.h"

#define MAX_CUTTERS MAX_BUILDINGS

typedef struct
{
    unsigned short building_id;
    unsigned int pending_right;
    unsigned int pending_left;
    unsigned char active;
} CutterState;

typedef struct
{
    CutterState cutters[MAX_CUTTERS];
} CutterSystem;

void cutterInit(CutterSystem *system);

void cutterUpdate(
    CutterSystem *system,
    const Factory *factory,
    BeltSystem *belts,
    ItemPool *items
);

#endif
