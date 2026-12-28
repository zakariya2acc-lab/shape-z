#ifndef ITEM_H
#define ITEM_H

#include "shape.h"

typedef enum {
    ITEM_NONE = 0,
    ITEM_SHAPE,
    ITEM_COLOR
} ItemType;

typedef struct {
    ItemType type;

    union {
        ShapeData shape;
        ShapeColor color;
    } data;

    unsigned int id;
} Item;

void itemInit(Item *item);

int itemIsValid(const Item *item);

int itemCopy(
    const Item *source,
    Item *destination
);

#endif