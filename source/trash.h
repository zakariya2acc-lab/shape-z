#ifndef TRASH_H
#define TRASH_H

#include "factory.h"
#include "belt.h"
#include "item_pool.h"

/* Consume any item that reaches a trash station's input belt. */
void trashUpdate(
    const Factory *factory,
    BeltSystem *belts,
    ItemPool *items
);

#endif
