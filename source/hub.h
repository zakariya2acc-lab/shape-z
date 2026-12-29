#ifndef HUB_H
#define HUB_H

#include "belt.h"
#include "item_pool.h"

#define HUB_WORLD_X 126
#define HUB_WORLD_Y 126
#define HUB_WORLD_WIDTH 4
#define HUB_WORLD_HEIGHT 4

typedef struct
{
    unsigned int shapes_delivered;
    unsigned int items_rejected;
} HubState;

void hubInit(HubState *hub);
void hubUpdate(HubState *hub, BeltSystem *belts, ItemPool *items);
const char *hubGetTargetCode(unsigned int delivered);
const char *hubGetTargetName(unsigned int delivered);
unsigned int hubGetTaskGoal(unsigned int delivered);
unsigned int hubGetTaskProgress(unsigned int delivered);
unsigned int hubGetTaskLevel(unsigned int delivered);

#endif
