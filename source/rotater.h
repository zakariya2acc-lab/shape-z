
#ifndef ROTATER_H
#define ROTATER_H

#include "factory.h"
#include "belt.h"
#include "item_pool.h"

#define MAX_ROTATERS MAX_BUILDINGS

typedef struct
{
    unsigned short building_id;
    unsigned int pending_item;
    unsigned char active;
} RotaterState;

typedef struct
{
    RotaterState rotaters[MAX_ROTATERS];
} RotaterSystem;

void rotaterInit(RotaterSystem *system);

void rotaterUpdate(
    RotaterSystem *system,
    const Factory *factory,
    BeltSystem *belts,
    ItemPool *items,
    unsigned char rotation_mode
);

#endif
