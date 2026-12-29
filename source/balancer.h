
#ifndef BALANCER_H
#define BALANCER_H

#include "factory.h"
#include "belt.h"
#include "item_pool.h"

#define MAX_BALANCERS MAX_BUILDINGS

typedef struct
{
    unsigned short building_id;
    unsigned int pending_item;
    unsigned char next_output;
    unsigned char active;
} BalancerState;

typedef struct
{
    BalancerState balancers[MAX_BALANCERS];
} BalancerSystem;

void balancerInit(BalancerSystem *system);

void balancerUpdate(
    BalancerSystem *system,
    const Factory *factory,
    BeltSystem *belts,
    ItemPool *items
);

#endif
