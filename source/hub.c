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

const char *hubGetTargetCode(unsigned int delivered)
{
    if (delivered < 10)
        return "SuSuSuSu";

    if (delivered < 25)
        return "CuCuCuCu";

    if (delivered < 50)
        return "CrCrCrCr";

    return "CuCuCuCu:CrCrCrCr";
}

const char *hubGetTargetName(unsigned int delivered)
{
    if (delivered < 10)
        return "FULL STAR";
    if (delivered < 25)
        return "FULL CIRCLE";
    if (delivered < 50)
        return "RED CIRCLE";
    return "2-LAYER RED CIRCLE";
}

unsigned int hubGetTaskGoal(unsigned int delivered)
{
    if (delivered < 10) return 10;
    if (delivered < 25) return 25;
    if (delivered < 50) return 50;
    return 100;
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
