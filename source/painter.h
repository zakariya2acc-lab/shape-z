
#ifndef PAINTER_H
#define PAINTER_H

#include "factory.h"
#include "belt.h"
#include "item_pool.h"
#include "shape.h"

#define MAX_PAINTERS MAX_BUILDINGS

typedef struct
{
    unsigned short building_id;
    unsigned int pending_item;

    ShapeData pending_shape;
    ShapeColor pending_color;

    unsigned char has_shape;
    unsigned char has_color;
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
