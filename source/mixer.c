
#include "mixer.h"

#include "machine_ports.h"
#include "belt_simulation.h"
#include "shape_color.h"

static MixerState *getMixer(
    MixerSystem *system,
    unsigned short building_id
)
{
    for (int i = 0; i < MAX_MIXERS; i++)
    {
        MixerState *state = &system->mixers[i];

        if (state->active &&
            state->building_id == building_id)
            return state;
    }

    for (int i = 0; i < MAX_MIXERS; i++)
    {
        MixerState *state = &system->mixers[i];

        if (!state->active)
        {
            state->building_id = building_id;
            state->first_color = COLOR_NONE;
            state->pending_item = 0;
            state->first_input = 0;
            state->has_first_color = 0;
            state->active = 1;
            return state;
        }
    }

    return 0;
}

void mixerInit(MixerSystem *system)
{
    if (system == 0)
        return;

    for (int i = 0; i < MAX_MIXERS; i++)
    {
        system->mixers[i].building_id = 0;
        system->mixers[i].first_color = COLOR_NONE;
        system->mixers[i].pending_item = 0;
        system->mixers[i].first_input = 0;
        system->mixers[i].has_first_color = 0;
        system->mixers[i].active = 0;
    }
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

void mixerUpdate(
    MixerSystem *system,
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
            building->type != BUILDING_MIXER)
            continue;

        MixerState *state =
            getMixer(system, building->id);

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

        ShapeColor receivedColor;

        if (!state->has_first_color)
        {
            if (takeColor(
                belts, items,
                input1X, input1Y,
                &receivedColor))
            {
                state->first_color = receivedColor;
                state->first_input = 1;
                state->has_first_color = 1;
            }
            else if (takeColor(
                belts, items,
                input2X, input2Y,
                &receivedColor))
            {
                state->first_color = receivedColor;
                state->first_input = 2;
                state->has_first_color = 1;
            }
        }

        if (!state->has_first_color)
            continue;

        /* Do not consume the second color unless there is room
           to create the mixed output item. */
        if (items->item_count >= MAX_ITEMS)
            continue;

        int secondReceived = 0;

        if (state->first_input == 1)
        {
            secondReceived = takeColor(
                belts, items,
                input2X, input2Y,
                &receivedColor
            );
        }
        else
        {
            secondReceived = takeColor(
                belts, items,
                input1X, input1Y,
                &receivedColor
            );
        }

        if (!secondReceived)
            continue;

        ShapeColor mixed = shapeMixColors(
            state->first_color,
            receivedColor
        );

        Item output;
        itemInit(&output);
        output.type = ITEM_COLOR;
        output.data.color = mixed;

        unsigned int newID = items->next_item_id;

        if (!itemPoolCreate(items, &output))
            continue;

        state->pending_item = newID;
        state->has_first_color = 0;
        state->first_color = COLOR_NONE;
        state->first_input = 0;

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
