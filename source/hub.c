#include "hub.h"

#include "belt_simulation.h"
#include "shape_code.h"
#include "shape_compare.h"

static int hubContains(int x, int y)
{
    return x >= HUB_WORLD_X &&
           x < HUB_WORLD_X + HUB_WORLD_WIDTH &&
           y >= HUB_WORLD_Y &&
           y < HUB_WORLD_Y + HUB_WORLD_HEIGHT;
}

static void getBeltDestination(const BeltSegment *segment, int *x, int *y)
{
    *x = segment->x;
    *y = segment->y;

    switch (segment->direction)
    {
        case BELT_UP:    (*y)--; break;
        case BELT_RIGHT: (*x)++; break;
        case BELT_DOWN:  (*y)++; break;
        case BELT_LEFT:  (*x)--; break;
    }
}

typedef struct
{
    const char *code;
    const char *name;
    unsigned int cumulative_goal;
} HubOrder;

static const HubOrder hubOrders[] =
{
    { "SuSuSuSu", "FULL STAR", 10 },
    { "CuCuCuCu", "FULL CIRCLE", 25 },
    { "CrCrCrCr", "RED CIRCLE", 50 },
    { "CrCrCrCr:CrCrCrCr", "2-LAYER RED CIRCLE", 100 },
    { "RuRuRuRu", "FULL RECTANGLE", 150 },
    { "WuWuWuWu", "FULL WINDMILL", 200 },
    { "SwSwSwSw", "WHITE STAR", 250 },
    { "CyCyCyCy:CyCyCyCy", "2-LAYER CYAN CIRCLE", 300 }
};

#define HUB_ORDER_COUNT (sizeof(hubOrders) / sizeof(hubOrders[0]))
#define HUB_ORDER_CYCLE 300u

static unsigned int hubOrderIndex(unsigned int delivered)
{
    unsigned int withinCycle = delivered % HUB_ORDER_CYCLE;
    for (unsigned int i = 0; i < HUB_ORDER_COUNT; i++)
        if (withinCycle < hubOrders[i].cumulative_goal)
            return i;
    return HUB_ORDER_COUNT - 1;
}

static unsigned int hubPreviousGoal(unsigned int index)
{
    return index == 0 ? 0 : hubOrders[index - 1].cumulative_goal;
}

const char *hubGetTargetCode(unsigned int delivered)
{
    return hubOrders[hubOrderIndex(delivered)].code;
}

const char *hubGetTargetName(unsigned int delivered)
{
    return hubOrders[hubOrderIndex(delivered)].name;
}

unsigned int hubGetTaskGoal(unsigned int delivered)
{
    unsigned int index = hubOrderIndex(delivered);
    return hubOrders[index].cumulative_goal - hubPreviousGoal(index);
}

unsigned int hubGetTaskProgress(unsigned int delivered)
{
    unsigned int withinCycle = delivered % HUB_ORDER_CYCLE;
    unsigned int index = hubOrderIndex(delivered);
    return withinCycle - hubPreviousGoal(index);
}

unsigned int hubGetTaskLevel(unsigned int delivered)
{
    return (delivered / HUB_ORDER_CYCLE) * HUB_ORDER_COUNT +
           hubOrderIndex(delivered) + 1;
}

void hubInit(HubState *hub)
{
    if (hub == 0)
        return;

    hub->shapes_delivered = 0;
    hub->items_rejected = 0;
}

/*
 * Shapes are accepted only when they exactly match the current Hub
 * request. Invalid and non-matching items are rejected and removed
 * so they cannot block the input belt forever.
 */
void hubUpdate(HubState *hub, BeltSystem *belts, ItemPool *items)
{
    if (hub == 0 || belts == 0 || items == 0)
        return;

    for (int i = 0; i < MAX_BELT_SEGMENTS; i++)
    {
        BeltSegment *segment = &belts->segments[i];

        if (!segment->active || segment->item_id == 0 ||
            segment->progress < BELT_PROGRESS_MAX - 1)
            continue;

        int destinationX;
        int destinationY;
        getBeltDestination(segment, &destinationX, &destinationY);

        if (!hubContains(destinationX, destinationY))
            continue;

        unsigned int itemID = segment->item_id;
        Item *item = itemPoolGet(items, itemID);

        if (item == 0)
        {
            segment->item_id = 0;
            segment->progress = 0;
            continue;
        }

        int accepted = 0;
        if (item->type == ITEM_SHAPE && itemIsValid(item))
        {
            ShapeData target;
            const char *targetCode =
                hubGetTargetCode(hub->shapes_delivered);

            if (shapeParseCode(targetCode, &target))
                accepted = shapeEquals(&item->data.shape, &target);
        }

        if (itemPoolRemove(items, itemID))
        {
            segment->item_id = 0;
            segment->progress = 0;

            if (accepted)
                hub->shapes_delivered++;
            else
                hub->items_rejected++;
        }
    }
}
