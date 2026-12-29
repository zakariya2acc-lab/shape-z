#include "tunnel.h"

#include "machine_ports.h"
#include "belt_simulation.h"

static int findSegmentAt(
    const BeltSystem *belts,
    int x,
    int y
)
{
    for (int i = 0; i < MAX_BELT_SEGMENTS; i++)
    {
        const BeltSegment *segment = &belts->segments[i];
        if (segment->active && segment->x == x && segment->y == y)
            return i;
    }
    return -1;
}

static void transferThroughTunnel(
    const Building *entry,
    const Building *exit,
    BeltSystem *belts,
    ItemPool *items
)
{
    int inputX, inputY;
    int outputX, outputY;
    machineGetInputPosition(entry, &inputX, &inputY);
    machineGetOutputPosition(exit, &outputX, &outputY);

    int inputIndex = findSegmentAt(belts, inputX, inputY);
    int outputIndex = findSegmentAt(belts, outputX, outputY);

    if (inputIndex < 0 || outputIndex < 0 ||
        inputIndex == outputIndex)
        return;

    BeltSegment *input = &belts->segments[inputIndex];
    BeltSegment *output = &belts->segments[outputIndex];

    if (input->item_id == 0 || output->item_id != 0)
        return;

    unsigned int itemID = input->item_id;
    Item *item = itemPoolGet(items, itemID);

    if (item == 0 || !itemIsValid(item))
    {
        if (item != 0)
            itemPoolRemove(items, itemID);
        input->item_id = 0;
        input->progress = 0;
        return;
    }

    /* Keep the source item safe until the exit belt accepts it. */
    if (beltInsertItem(belts, outputX, outputY, itemID))
    {
        input->item_id = 0;
        input->progress = 0;
    }
}

void tunnelUpdate(
    const Factory *factory,
    BeltSystem *belts,
    ItemPool *items
)
{
    if (factory == 0 || belts == 0 || items == 0)
        return;

    const Building *tunnels[MAX_BUILDINGS];
    int tunnelCount = 0;

    for (int i = 0; i < factory->building_count; i++)
    {
        const Building *building = &factory->buildings[i];
        if (building->active && building->type == BUILDING_TUNNEL &&
            tunnelCount < MAX_BUILDINGS)
        {
            tunnels[tunnelCount++] = building;
        }
    }

    /* Every two placed endpoints create a bidirectional tunnel link. */
    for (int i = 0; i + 1 < tunnelCount; i += 2)
    {
        const Building *first = tunnels[i];
        const Building *second = tunnels[i + 1];

        transferThroughTunnel(first, second, belts, items);
        transferThroughTunnel(second, first, belts, items);
    }
}
