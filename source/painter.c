
#include "painter.h"

#include "machine_ports.h"
#include "belt_simulation.h"
#include "shape_paint.h"
#include "shape_color.h"

static PainterState *getPainter(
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

    for (int i = 0; i < MAX_PAINTERS; i++)
    {
        PainterState *state = &system->painters[i];

        if (!state->active)
        {
            state->building_id = building_id;
            state->pending_item = 0;
            state->pending_color = COLOR_NONE;
            state->has_shape = 0;
            state->has_color = 0;
            state->active = 1;
            shapeInit(&state->pending_shape);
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
        PainterState *state = &system->painters[i];

        state->building_id = 0;
        state->pending_item = 0;
        state->pending_color = COLOR_NONE;
        state->has_shape = 0;
        state->has_color = 0;
        state->active = 0;
        shapeInit(&state->pending_shape);
    }
}

static int takeShape(
    BeltSystem *belts,
    ItemPool *items,
    int x,
    int y,
    ShapeData *shape
)
{
    for (int i = 0; i < MAX_BELT_SEGMENTS; i++)
    {
        BeltSegment *segment = &belts->segments[i];

        if (!segment->active ||
            segment->x != x ||
            segment->y != y ||
            segment->item_id == 0)
            continue;

        Item *source = itemPoolGet(items, segment->item_id);

        if (source == 0 || source->type != ITEM_SHAPE)
            continue;

        ShapeData found = source->data.shape;

        if (!shapeIsValid(&found))
            continue;

        unsigned int sourceID = segment->item_id;

        if (!itemPoolRemove(items, sourceID))
            return 0;

        segment->item_id = 0;
        segment->progress = 0;
        *shape = found;

        return 1;
    }

    return 0;
}

static int takeColor(
    BeltSystem *belts,
    ItemPool *items,
    int x,
    int y,
    ShapeColor *color
)
{
    for (int i = 0; i < MAX_BELT_SEGMENTS; i++)
    {
        BeltSegment *segment = &belts->segments[i];

        if (!segment->active ||
            segment->x != x ||
            segment->y != y ||
            segment->item_id == 0)
            continue;

        Item *source = itemPoolGet(items, segment->item_id);

        if (source == 0 || source->type != ITEM_COLOR)
            continue;

        ShapeColor found = source->data.color;

        if (!shapeColorIsValid(found))
            continue;

        unsigned int sourceID = segment->item_id;

        if (!itemPoolRemove(items, sourceID))
            return 0;

        segment->item_id = 0;
        segment->progress = 0;
        *color = found;

        return 1;
    }

    return 0;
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

        int outputX, outputY;

        machineGetOutputPosition(
            building, &outputX, &outputY
        );

        if (state->pending_item != 0)
        {
            if (!beltInsertItem(
                belts,
                outputX,
                outputY,
                state->pending_item))
                continue;

            state->pending_item = 0;
        }

        int input1X, input1Y;
        int input2X, input2Y;

        machineGetDualInputPositions(
            building,
            &input1X, &input1Y,
            &input2X, &input2Y
        );

        if (!state->has_shape)
        {
            if (takeShape(
                belts, items,
                input1X, input1Y,
                &state->pending_shape))
            {
                state->has_shape = 1;
            }
            else if (takeShape(
                belts, items,
                input2X, input2Y,
                &state->pending_shape))
            {
                state->has_shape = 1;
            }
        }

        if (!state->has_color)
        {
            if (takeColor(
                belts, items,
                input1X, input1Y,
                &state->pending_color))
            {
                state->has_color = 1;
            }
            else if (takeColor(
                belts, items,
                input2X, input2Y,
                &state->pending_color))
            {
                state->has_color = 1;
            }
        }

        if (!state->has_shape || !state->has_color)
            continue;

        ShapeData painted;

        if (!shapePaint(
            &state->pending_shape,
            state->pending_color,
            &painted))
            continue;

        Item output;
        itemInit(&output);
        output.type = ITEM_SHAPE;
        output.data.shape = painted;

        unsigned int newID = items->next_item_id;
        if (newID == 0)
            newID = 1;

        if (!itemPoolCreate(items, &output))
            continue;

        state->pending_item = newID;

        state->has_shape = 0;
        state->has_color = 0;
        state->pending_color = COLOR_NONE;
        shapeInit(&state->pending_shape);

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
