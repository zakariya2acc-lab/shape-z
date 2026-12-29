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

/* Campaign objectives follow the core Shapez loop:
   extract, cut, rotate, paint, mix and stack. */
static const HubOrder hubOrders[] =
{
    { "CuCuCuCu", "FULL CIRCLE", 10 },
    { "----CuCu", "HALF CIRCLE", 25 },
    { "RuRuRuRu", "FULL RECTANGLE", 45 },
    { "RuRu----", "HALF RECTANGLE", 65 },
    { "Cu----Cu", "TWO CIRCLE QUADRANTS", 90 },
    { "Cu------", "ONE CIRCLE QUADRANT", 120 },
    { "CrCrCrCr", "RED CIRCLE", 155 },
    { "RrRr----", "HALF RED RECTANGLE", 195 },
    { "CpCpCpCp", "PURPLE CIRCLE", 240 },
    { "ScScScSc", "CYAN STAR", 290 },
    { "CrCrCrCr:CrCrCrCr", "2-LAYER RED CIRCLE", 345 },
    { "SwSwSwSw:SwSwSwSw:SwSwSwSw", "3-LAYER WHITE STAR", 405 },
    { "WwWwWwWw", "WHITE WINDMILL", 440 },
    { "RyRyRyRy", "YELLOW RECTANGLE", 480 },
    { "CbCbCbCb:SwSwSwSw", "2-LAYER BLUE CIRCLE", 525 },
    { "WgWgWgWg:CpCpCpCp:SuSuSuSu", "3-LAYER MIXED SHAPES", 575 },
    { "CrCrCrCr:RuRuRuRu:WwWwWwWw", "3-LAYER FACTORY MIX", 630 },
    { "CyCyCyCy:CyCyCyCy:CyCyCyCy:CyCyCyCy", "4-LAYER CYAN CIRCLE", 690 },
    { "CpCpCpCp:CpCpCpCp:CpCpCpCp:CpCpCpCp", "4-LAYER PURPLE CIRCLE", 755 },
    { "RyRyRyRy:RyRyRyRy:RyRyRyRy:RyRyRyRy", "4-LAYER YELLOW RECTANGLE", 825 },
    { "WwWwWwWw:WwWwWwWw:WwWwWwWw:WwWwWwWw", "4-LAYER WHITE WINDMILL", 900 },
    { "SwSwSwSw:SwSwSwSw:SwSwSwSw:SwSwSwSw", "4-LAYER WHITE STAR", 980 },
    { "CrCrCrCr:WgWgWgWg:CbCbCbCb:RuRuRuRu", "4-LAYER SHAPE MIX", 1065 },
    { "CpCpCpCp:RrRrRrRr:CyCyCyCy:SuSuSuSu", "4-LAYER COLOR MIX", 1155 },
    { "WwWwWwWw:CrCrCrCr:RyRyRyRy:CgCgCgCg", "4-LAYER ADVANCED MIX", 1250 },
    { "CbCbCbCb:WgWgWgWg:RyRyRyRy:SwSwSwSw", "FINAL FACTORY SHAPE", 1350 }
};

static const HubOrder freeplayOrders[] =
{
    { "CrCrCrCr:CrCrCrCr:CrCrCrCr:CrCrCrCr", "4-LAYER RED CIRCLE", 0 },
    { "CyCyCyCy:CyCyCyCy:CyCyCyCy:CyCyCyCy", "4-LAYER CYAN CIRCLE", 0 },
    { "WwWwWwWw:WwWwWwWw:WwWwWwWw:WwWwWwWw", "4-LAYER WHITE WINDMILL", 0 },
    { "RrRrRrRr:RrRrRrRr:RrRrRrRr:RrRrRrRr", "4-LAYER RED RECTANGLE", 0 }
};

#define HUB_ORDER_COUNT (sizeof(hubOrders) / sizeof(hubOrders[0]))
#define HUB_FREEPLAY_COUNT (sizeof(freeplayOrders) / sizeof(freeplayOrders[0]))
#define HUB_CAMPAIGN_TOTAL 1350u
#define HUB_FREEPLAY_GOAL 75u

static unsigned int hubOrderIndex(unsigned int delivered)
{
    for (unsigned int i = 0; i < HUB_ORDER_COUNT; i++)
        if (delivered < hubOrders[i].cumulative_goal)
            return i;
    return HUB_ORDER_COUNT - 1;
}

static unsigned int hubPreviousGoal(unsigned int index)
{
    return index == 0 ? 0 : hubOrders[index - 1].cumulative_goal;
}

static unsigned int hubFreeplayIndex(unsigned int delivered)
{
    return ((delivered - HUB_CAMPAIGN_TOTAL) / HUB_FREEPLAY_GOAL) %
           HUB_FREEPLAY_COUNT;
}

const char *hubGetTargetCode(unsigned int delivered)
{
    if (delivered >= HUB_CAMPAIGN_TOTAL)
        return freeplayOrders[hubFreeplayIndex(delivered)].code;
    return hubOrders[hubOrderIndex(delivered)].code;
}

const char *hubGetTargetName(unsigned int delivered)
{
    if (delivered >= HUB_CAMPAIGN_TOTAL)
        return freeplayOrders[hubFreeplayIndex(delivered)].name;
    return hubOrders[hubOrderIndex(delivered)].name;
}

unsigned int hubGetTaskGoal(unsigned int delivered)
{
    if (delivered >= HUB_CAMPAIGN_TOTAL)
        return HUB_FREEPLAY_GOAL;

    unsigned int index = hubOrderIndex(delivered);
    return hubOrders[index].cumulative_goal - hubPreviousGoal(index);
}

unsigned int hubGetTaskProgress(unsigned int delivered)
{
    if (delivered >= HUB_CAMPAIGN_TOTAL)
        return (delivered - HUB_CAMPAIGN_TOTAL) % HUB_FREEPLAY_GOAL;

    unsigned int index = hubOrderIndex(delivered);
    return delivered - hubPreviousGoal(index);
}

unsigned int hubGetTaskLevel(unsigned int delivered)
{
    if (delivered >= HUB_CAMPAIGN_TOTAL)
        return HUB_ORDER_COUNT + 1 +
               (delivered - HUB_CAMPAIGN_TOTAL) / HUB_FREEPLAY_GOAL;
    return hubOrderIndex(delivered) + 1;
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
