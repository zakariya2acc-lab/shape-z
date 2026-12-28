#ifndef ITEM_POOL_H
#define ITEM_POOL_H

#include "item.h"

#define MAX_ITEMS 256

typedef struct {
    Item items[MAX_ITEMS];
    unsigned char active[MAX_ITEMS];

    unsigned short item_count;
    unsigned int next_item_id;
} ItemPool;

void itemPoolInit(ItemPool *pool);

int itemPoolCreate(
    ItemPool *pool,
    const Item *source
);

Item *itemPoolGet(
    ItemPool *pool,
    unsigned int id
);

int itemPoolRemove(
    ItemPool *pool,
    unsigned int id
);

#endif