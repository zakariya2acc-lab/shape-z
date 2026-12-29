#include "extractor.h"

#include "item.h"
#include "shape.h"
#include "world.h"
#include "belt_simulation.h"
#include "machine_ports.h"

#define EXTRACTOR_INTERVAL_MS 1000

static ExtractorTimer *findTimer(ExtractorSystem *system, unsigned short building_id)
{
    for (int i = 0; i < MAX_EXTRACTORS; i++)
        if (system->timers[i].active && system->timers[i].building_id == building_id)
            return &system->timers[i];
    return 0;
}

static ExtractorTimer *getTimer(ExtractorSystem *system, unsigned short building_id)
{
    ExtractorTimer *timer = findTimer(system, building_id);
    if (timer != 0) return timer;
    for (int i = 0; i < MAX_EXTRACTORS; i++)
    {
        timer = &system->timers[i];
        if (!timer->active)
        {
            timer->building_id = building_id;
            timer->elapsed_ms = 0;
            timer->active = 1;
            return timer;
        }
    }
    return 0;
}

void extractorInit(ExtractorSystem *system)
{
    if (system == 0) return;
    for (int i = 0; i < MAX_EXTRACTORS; i++)
    {
        system->timers[i].building_id = 0;
        system->timers[i].elapsed_ms = 0;
        system->timers[i].active = 0;
    }
}

static int produceItem(const WorldState *world, ItemPool *items, BeltSystem *belts,
                       int resourceX, int resourceY, int outputX, int outputY)
{
    if (world == 0 || items == 0 || belts == 0) return 0;

    Item item;
    itemInit(&item);

    WorldResourceType resource = worldGetResourceAt(world, resourceX, resourceY, 0);
    if (resource == WORLD_RESOURCE_SHAPE)
    {
        item.type = ITEM_SHAPE;
        if (!worldGetShapeAt(world, resourceX, resourceY, &item.data.shape))
            return 0;
    }
    else if (resource == WORLD_RESOURCE_COLOR)
    {
        item.type = ITEM_COLOR;
        if (!worldGetColorAt(world, resourceX, resourceY, &item.data.color))
            return 0;
    }
    else return 0;

    if (!itemIsValid(&item) || !itemPoolCreate(items, &item))
        return 0;

    unsigned int item_id = items->next_item_id - 1;
    if (!beltInsertItem(belts, outputX, outputY, item_id))
    {
        itemPoolRemove(items, item_id);
        return 0;
    }
    return 1;
}

void extractorUpdate(ExtractorSystem *system, const WorldState *world,
                     const Factory *factory, BeltSystem *belts,
                     ItemPool *items, unsigned int *shapes_extracted,
                     unsigned int *colors_extracted, unsigned int delta_time)
{
    if (system == 0 || world == 0 || factory == 0 || belts == 0 || items == 0)
        return;

    for (int i = 0; i < factory->building_count; i++)
    {
        const Building *building = &factory->buildings[i];
        if (!building->active || building->type != BUILDING_EXTRACTOR)
            continue;

        ExtractorTimer *timer = getTimer(system, building->id);
        if (timer == 0) continue;

        if (worldGetResourceAt(world, building->x, building->y, 0) == WORLD_RESOURCE_NONE)
        {
            timer->elapsed_ms = 0;
            continue;
        }

        if (timer->elapsed_ms < EXTRACTOR_INTERVAL_MS)
            timer->elapsed_ms += delta_time;

        if (timer->elapsed_ms >= EXTRACTOR_INTERVAL_MS)
        {
            int outputX, outputY;
            machineGetOutputPosition(building, &outputX, &outputY);
            unsigned char resourceIndex = 0;
            WorldResourceType resourceType =
                worldGetResourceAt(world, building->x, building->y, &resourceIndex);

            if (produceItem(world, items, belts, building->x, building->y, outputX, outputY))
            {
                timer->elapsed_ms = 0;
                if (resourceType == WORLD_RESOURCE_SHAPE && shapes_extracted != 0)
                    (*shapes_extracted)++;
                else if (resourceType == WORLD_RESOURCE_COLOR && colors_extracted != 0)
                    (*colors_extracted)++;
            }
        }
    }
}
