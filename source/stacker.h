
#ifndef STACKER_H
#define STACKER_H

#include "factory.h"
#include "belt.h"
#include "item_pool.h"
#include "shape.h"

#define MAX_STACKERS MAX_BUILDINGS

typedef struct
{
    unsigned short building_id;
    unsigned int pending_item;
    ShapeData first_shape;
    unsigned char first_input;
    unsigned char has_first_shape;
    unsigned char active;
} StackerState;

typedef struct
{
    StackerState stackers[MAX_STACKERS];
} StackerSystem;

void stackerInit(StackerSystem *system);

void stackerUpdate(
    StackerSystem *system,
    const Factory *factory,
    BeltSystem *belts,
    ItemPool *items
);

#endif
