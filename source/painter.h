
#ifndef PAINTER_H
#define PAINTER_H

#include "factory.h"
#include "belt.h"
#include "item_pool.h"

#define MAX_PAINTERS MAX_BUILDINGS

typedef struct
{
    unsigned short building_id;
    unsigned int pending_item;
    unsigned char active;
} PainterState;

typedef struct
{
    PainterState painters[MAX_PAINTERS];
} PainterSystem;

void painterInit(PainterSystem *system);

void painterUpdate(
    PainterSystem *system,
    const Factory *factory,
    BeltSystem *belts,
    ItemPool *items
);

#endif
