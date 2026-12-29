
#include "extractor.h"

#include "item.h"
#include "shape.h"
#include "belt_simulation.h"

#define EXTRACTOR_INTERVAL_MS 1000

static ExtractorTimer *findTimer(
    ExtractorSystem *system,
    unsigned short building_id
)
{
    for (int i = 0; i < MAX_EXTRACTORS; i++)
    {
        ExtractorTimer *timer = &system->timers[i];

        if (timer->active &&
            timer->building_id == building_id)
            return timer;
    }

    return 0;
}

static ExtractorTimer *getTimer(
    ExtractorSystem *system,
    unsigned short building_id
)
{
    ExtractorTimer *timer =
        findTimer(system, building_id);

    if (timer != 0)
        return timer;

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
    if (system == 0)
        return;

    for (int i = 0; i < MAX_EXTRACTORS; i++)
    {
        system->timers[i].building_id = 0;
        system->timers[i].elapsed_ms = 0;
        system->timers[i].active = 0;
    }
}

static void getOutputPosition(
    const Building *building,
    int *x,
    int *y
)
{
    *x = building->x;
    *y = building->y;

    switch (building->rotation)
    {
        case BELT_UP:
            (*y)--;
            break;

        case BELT_RIGHT:
            (*x)++;
            break;

        case BELT_DOWN:
            (*y)++;
            break;

        case BELT_LEFT:
            (*x)--;
            break;
    }
}

static int produceItem(
    ItemPool *items,
    BeltSystem *belts,
    int x,
    int y
)
{
    if (items == 0 || belts == 0)
        return 0;

    Item item;
    itemInit(&item);

    item.type = ITEM_SHAPE;
    item.data.shape.layer_count = 1;

    item.data.shape.layer[0].part[0].shape =
        SHAPE_CIRCLE;

    item.data.shape.layer[0].part[0].color =
        COLOR_RED;

    if (!itemPoolCreate(items, &item))
        return 0;

    unsigned int item_id = items->next_item_id - 1;

    if (!beltInsertItem(belts, x, y, item_id))
    {
        itemPoolRemove(items, item_id);
        return 0;
    }

    return 1;
}

void extractorUpdate(
    ExtractorSystem *system,
    const Factory *factory,
    BeltSystem *belts,
    ItemPool *items,
    unsigned int delta_time
)
{
    if (system == 0 ||
        factory == 0 ||
        belts == 0 ||
        items == 0)
        return;

    for (int i = 0; i < factory->building_count; i++)
    {
        const Building *building =
            &factory->buildings[i];

        if (!building->active ||
            building->type != BUILDING_EXTRACTOR)
            continue;

        ExtractorTimer *timer =
            getTimer(system, building->id);

        if (timer == 0)
            continue;

        if (timer->elapsed_ms < EXTRACTOR_INTERVAL_MS)
        {
            timer->elapsed_ms += delta_time;
        }

        if (timer->elapsed_ms >= EXTRACTOR_INTERVAL_MS)
        {
            int outputX;
            int outputY;

            getOutputPosition(
                building,
                &outputX,
                &outputY
            );

            if (produceItem(
                items,
                belts,
                outputX,
                outputY))
            {
                timer->elapsed_ms = 0;
            }
        }
    }
}
