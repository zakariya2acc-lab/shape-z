#include "hub.h"

#include "belt_simulation.h"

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

void hubInit(HubState *hub)
{
    if (hub == 0)
        return;

    hub->shapes_delivered = 0;
}

/*
 * A shape is accepted when a full belt segment is pointing into
 * the four-by-four Hub footprint. The belt item is consumed only
 * after the Hub has verified that it is a valid shape.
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

        Item *item = itemPoolGet(items, segment->item_id);

        if (item == 0)
        {
            segment->item_id = 0;
            segment->progress = 0;
            continue;
        }

        if (item->type != ITEM_SHAPE || !itemIsValid(item))
            continue;

        if (itemPoolRemove(items, segment->item_id))
        {
            hub->shapes_delivered++;
            segment->item_id = 0;
            segment->progress = 0;
        }
    }
}
