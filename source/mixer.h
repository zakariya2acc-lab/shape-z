
#ifndef MIXER_H
#define MIXER_H

#include "factory.h"
#include "belt.h"
#include "item_pool.h"
#include "shape.h"

#define MAX_MIXERS MAX_BUILDINGS

typedef struct
{
    unsigned short building_id;
    ShapeColor first_color;
    unsigned int pending_item;
    unsigned char first_input;
    unsigned char has_first_color;
    unsigned char active;
} MixerState;

typedef struct
{
    MixerState mixers[MAX_MIXERS];
} MixerSystem;

void mixerInit(MixerSystem *system);

void mixerUpdate(
    MixerSystem *system,
    const Factory *factory,
    BeltSystem *belts,
    ItemPool *items
);

#endif
