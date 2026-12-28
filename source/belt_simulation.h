#ifndef BELT_SIMULATION_H
#define BELT_SIMULATION_H

#include "belt.h"
#include "item_pool.h"

#define BELT_PROGRESS_MAX 256

/* Put an item onto an empty belt segment. */
int beltInsertItem(
    BeltSystem *belt,
    int x,
    int y,
    unsigned int item_id
);

/* Advance items along the belt system. */
void beltUpdate(
    BeltSystem *belt,
    ItemPool *items,
    unsigned int delta_time
);

/* Check whether a belt segment contains an item. */
int beltHasItem(
    const BeltSystem *belt,
    int x,
    int y
);

#endif