
#include "stacker.h"

#include "machine_ports.h"
#include "belt_simulation.h"

static StackerState *getStacker(
    StackerSystem *system,
    unsigned short building_id
)
{
    for (int i = 0; i < MAX_STACKERS; i++)
    {
        StackerState *state = &system->stackers[i];

        if (state->active && state->building_id == building_id)
            return state;
    }

    for (int i = 0; i < MAX_STACKERS; i++)
    {
        StackerState *state = &system->stackers[i];

        if (!state->active)
        {
            state->building_id = building_id;
            state->pending_item = 0;
            state->first_input = 0;
            state->has_first_shape = 0;
            state->active = 1;
            shapeInit(&state->first_shape);
            return state;
        }
    }

    return 0;
}

void stackerInit(StackerSystem *system)
{
    if (system == 0)
        return;

    for (int i = 0; i < MAX_STACKERS; i++)
    {
        StackerState *state = &system->stackers[i];

        state->building_id = 0;
        state->pending_item = 0;
        state->first_input = 0;
        state->has_first_shape = 0;
        state->active = 0;
        shapeInit(&state->first_shape);
    }
}

static int takeShape(
    BeltSystem *belts,
    ItemPool *items,
    int x,
    int y,
    ShapeData *result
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

        Item *item = itemPoolGet(items, segment->item_id);

        if (item == 0 ||
            item->type != ITEM_SHAPE ||
            !shapeIsValid(&item->data.shape))
            continue;

        *result = item->data.shape;

        if (!itemPoolRemove(items, segment->item_id))
            return 0;

        segment->item_id = 0;
        segment->progress = 0;

        return 1;
    }

    return 0;
}

static int findShapeSegment(
    BeltSystem *belts,
    ItemPool *items,
    int x,
    int y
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

        Item *item = itemPoolGet(items, segment->item_id);

        if (item != 0 &&
            item->type == ITEM_SHAPE &&
            shapeIsValid(&item->data.shape))
            return i;
    }

    return -1;
}

static int stackShapes(
    const ShapeData *first,
    const ShapeData *second,
    ShapeData *output
)
{
    if (first == 0 || second == 0 || output == 0)
        return 0;

    if (!shapeIsValid(first) || !shapeIsValid(second))
        return 0;

    if (first->layer_count + second->layer_count > SHAPE_MAX_LAYERS)
        return 0;

    shapeInit(output);

    for (int i = 0; i < first->layer_count; i++)
        output->layer[i] = first->layer[i];

    for (int i = 0; i < second->layer_count; i++)
        output->layer[first->layer_count + i] = second->layer[i];

    output->layer_count =
        first->layer_count + second->layer_count;

    return shapeIsValid(output);
}

void stackerUpdate(
    StackerSystem *system,
    const Factory *factory,
    BeltSystem *belts,
    ItemPool *items
)
{
    if (system == 0 || factory == 0 ||
        belts == 0 || items == 0)
        return;

    for (int i = 0; i < factory->building_count; i++)
    {
        const Building *building = &factory->buildings[i];

        if (!building->active ||
            building->type != BUILDING_STACKER)
            continue;

        StackerState *state =
            getStacker(system, building->id);

        if (state == 0)
            continue;

        int x1, y1, x2, y2;
        int outputX, outputY;

        machineGetDualInputPositions(
            building, &x1, &y1, &x2, &y2
        );

        machineGetOutputPosition(
            building, &outputX, &outputY
        );

        if (state->pending_item == 0)
        {
            if (!state->has_first_shape)
            {
                ShapeData incoming;

                if (takeShape(belts, items, x1, y1, &incoming))
                {
                    state->first_shape = incoming;
                    state->first_input = 1;
                    state->has_first_shape = 1;
                }
                else if (takeShape(belts, items, x2, y2, &incoming))
                {
                    state->first_shape = incoming;
                    state->first_input = 2;
                    state->has_first_shape = 1;
                }
            }

            if (state->has_first_shape)
            {
                int secondX;
                int secondY;

                if (state->first_input == 1)
                {
                    secondX = x2;
                    secondY = y2;
                }
                else
                {
                    secondX = x1;
                    secondY = y1;
                }

                int secondIndex = findShapeSegment(
                    belts, items, secondX, secondY
                );

                if (secondIndex >= 0)
                {
                    BeltSegment *secondSegment =
                        &belts->segments[secondIndex];

                    Item *secondItem =
                        itemPoolGet(items, secondSegment->item_id);

                    ShapeData combined;

                    /*
                     * Keep the second shape on its belt if stacking
                     * would exceed the layer limit or item creation fails.
                     */
                    if (secondItem != 0 &&
                        stackShapes(
                            &state->first_shape,
                            &secondItem->data.shape,
                            &combined))
                    {
                        Item output;
                        itemInit(&output);
                        output.type = ITEM_SHAPE;
                        output.data.shape = combined;

                        unsigned int newID = items->next_item_id;

                        if (itemPoolCreate(items, &output))
                        {
                            itemPoolRemove(
                                items, secondSegment->item_id
                            );
                            secondSegment->item_id = 0;
                            secondSegment->progress = 0;

                            state->pending_item = newID;
                            state->has_first_shape = 0;
                            state->first_input = 0;
                            shapeInit(&state->first_shape);
                        }
                    }
                }
            }
        }

        if (state->pending_item != 0)
        {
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
