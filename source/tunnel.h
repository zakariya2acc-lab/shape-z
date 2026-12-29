#ifndef TUNNEL_H
#define TUNNEL_H

#include "factory.h"
#include "belt.h"
#include "item_pool.h"

/* Connect tunnel buildings in placement order, in pairs. */
void tunnelUpdate(
    const Factory *factory,
    BeltSystem *belts,
    ItemPool *items
);

#endif
