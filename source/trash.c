#include "trash.h"

#include "machine_ports.h"
#include "belt_simulation.h"

void trashUpdate(
    const Factory *factory,
    BeltSystem *belts,
    ItemPool *items
)
{
    if (factory == 0 || belts == 0 || items == 0)
        return;

    for (int i = 0; i < factory->building_count; i++)
    {
        const Building *building = &factory->buildings[i];
        if (!building->active || building->type != BUILDING_TRASH)
            continue;

        int inputX;
        int inputY;
        machineGetInputPosition(building, &inputX, &inputY);

        for (int b = 0; b < MAX_BELT_SEGMENTS; b++)
        {
            BeltSegment *segment = &belts->segments[b];
            if (!segment->active || segment->x != inputX ||
                segment->y != inputY || segment->item_id == 0)
                continue;

            unsigned int itemID = segment->item_id;
            itemPoolRemove(items, itemID);
            segment->item_id = 0;
            segment->progress = 0;
        }
    }
}
