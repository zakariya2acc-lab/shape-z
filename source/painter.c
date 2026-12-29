#include "painter.h"

#include "shape_paint.h"
#include "belt_simulation.h"

static PainterState *findPainter(
    PainterSystem *system,
    unsigned short building_id
)
{
    for (int i = 0; i < MAX_PAINTERS; i++)
    {
        PainterState *state = &system->painters[i];

        if (state->active &&
            state->building_id == building_id)
            return state;
    }

    return 0;
}

static PainterState *getPainter(
    PainterSystem *system,
    unsigned short building_id
)
{
    PainterState *state =
        findPainter(system, building_id);

    if (state != 0)
        return state;

    for (int i = 0; i < MAX_PAINTERS; i++)
    {
        state = &system->painters[i];

        if (!state->active)
        {
            state->building_id = building_id;
            state->pending_item = 0;
            state->active = 1;
            return state;
        }
    }

    return 0;
}

void painterInit(PainterSystem *system)
{
    if (system == 0)
        return;

    for (int i = 0; i < MAX_PAINTERS; i++)
    {
        system->painters[i].building_id = 0;
        system->painters[i].pending_item = 0;
        system->painters[i].active = 0;
    }
}

static void getInputPosition(
    const Building *building,
    int *x,
    int *y
)
{
    *x = building->x;
    *y = building->y;

    switch (building->rotation & 3)
    {
        case BELT_UP:    (*y)++; break;
        case BELT_RIGHT: (*x)--; break;
        case BELT_DOWN:  (*y)--; break;
        case BELT_LEFT:  (*x)++; break;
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

    switch (building->rotation & 3)
    {
        case BELT_UP:    (*y)--; break;
        case BELT_RIGHT: (*x)++; break;
        case BELT_DOWN:  (*y)++; break;
        case BELT_LEFT:  (*x)--; break;
    }
}

void painterUpdate(
    PainterSystem *system,
    const Factory *factory,
    BeltSystem *belts,
    ItemPool *items
)
{
    if (system == 0 ||
        factory == 0 ||
        belts == 0 ||
        items == 0)
        return;

    for (int i = 0; i < factory->building_count; i++)
    {
        const Building *building = &factory->buildings[i];

        if (!building->active ||
            building->type != BUILDING_PAINTER)
            continue;

        PainterState *state =
            getPainter(system, building->id);

        if (state == 0)
            continue;

        if (state->pending_item == 0)
        {
            int inputX, inputY;
            getInputPosition(building, &inputX, &inputY);

            for (int b = 0; b < MAX_BELT_SEGMENTS; b++)
            {
                BeltSegment *segment = &belts->segments[b];

                if (!segment->active ||
                    segment->x != inputX ||
                    segment->y != inputY ||
                    segment->item_id == 0)
                    continue;

                Item *source =
                    itemPoolGet(items, segment->item_id);

                if (source == 0 ||
                    source->type != ITEM_SHAPE)
                    continue;

                ShapeData painted;
                if (!shapePaint(
                    &source->data.shape,
                    COLOR_RED,
                    &painted))
                    continue;

                Item output;
                itemInit(&output);
                output.type = ITEM_SHAPE;
                output.data.shape = painted;

                unsigned int sourceID = segment->item_id;

                if (!itemPoolCreate(items, &output))
                    break;

                state->pending_item = items->next_item_id - 1;
                itemPoolRemove(items, sourceID);

                segment->item_id = 0;
                segment->progress = 0;
                break;
            }
        }

        if (state->pending_item != 0)
        {
            int outputX, outputY;
            getOutputPosition(building, &outputX, &outputY);

            if (beltInsertItem(
                belts,
                outputX,
                outputY,
                state->pending_item))
            {
                state->pending_item = 0;
            }
        }
    }
}
