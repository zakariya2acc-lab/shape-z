
#include "cutter.h"

#include "machine_ports.h"
#include "shape_operations.h"
#include "belt_simulation.h"

static CutterState *findCutter(
    CutterSystem *system,
    unsigned short building_id
)
{
    for (int i = 0; i < MAX_CUTTERS; i++)
    {
        CutterState *state = &system->cutters[i];

        if (state->active &&
            state->building_id == building_id)
            return state;
    }

    return 0;
}

static CutterState *getCutter(
    CutterSystem *system,
    unsigned short building_id
)
{
    CutterState *state =
        findCutter(system, building_id);

    if (state != 0)
        return state;

    for (int i = 0; i < MAX_CUTTERS; i++)
    {
        state = &system->cutters[i];

        if (!state->active)
        {
            state->building_id = building_id;
            state->pending_right = 0;
            state->pending_left = 0;
            state->active = 1;
            return state;
        }
    }

    return 0;
}

void cutterInit(CutterSystem *system)
{
    if (system == 0)
        return;

    for (int i = 0; i < MAX_CUTTERS; i++)
    {
        system->cutters[i].building_id = 0;
        system->cutters[i].pending_right = 0;
        system->cutters[i].pending_left = 0;
        system->cutters[i].active = 0;
    }
}

void cutterUpdate(
    CutterSystem *system,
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
        const Building *building =
            &factory->buildings[i];

        if (!building->active ||
            building->type != BUILDING_CUTTER)
            continue;

        CutterState *state =
            getCutter(system, building->id);

        if (state == 0)
            continue;

        int inputX;
        int inputY;

        machineGetInputPosition(
            building,
            &inputX,
            &inputY
        );

        int inputIndex = -1;

        for (int b = 0; b < MAX_BELT_SEGMENTS; b++)
        {
            BeltSegment *segment = &belts->segments[b];

            if (segment->active &&
                segment->x == inputX &&
                segment->y == inputY &&
                segment->item_id != 0)
            {
                inputIndex = b;
                break;
            }
        }

        if (inputIndex >= 0 &&
            state->pending_right == 0 &&
            state->pending_left == 0)
        {
            BeltSegment *input =
                &belts->segments[inputIndex];

            unsigned int sourceID = input->item_id;
            Item *source = itemPoolGet(items, sourceID);

            if (source != 0 &&
                source->type == ITEM_SHAPE &&
                shapeIsValid(&source->data.shape))
            {
                ShapeData firstShape;
                ShapeData secondShape;

                if (shapeCut(
                    &source->data.shape,
                    building->rotation,
                    &firstShape,
                    &secondShape))
                {
                    unsigned int rightID = 0;
                    unsigned int leftID = 0;
                    int rightCreated = 0;
                    int leftCreated = 0;

                    /*
                     * A cut may produce an empty half.
                     * Empty halves are not physical items and
                     * must not block the cutter forever.
                     */
                    if (!shapeIsEmpty(&firstShape))
                    {
                        Item rightItem;
                        itemInit(&rightItem);
                        rightItem.type = ITEM_SHAPE;
                        rightItem.data.shape = firstShape;

                        rightID = items->next_item_id;
                        rightCreated =
                            itemPoolCreate(items, &rightItem);
                    }
                    else
                    {
                        rightCreated = 1;
                    }

                    if (rightCreated &&
                        !shapeIsEmpty(&secondShape))
                    {
                        Item leftItem;
                        itemInit(&leftItem);
                        leftItem.type = ITEM_SHAPE;
                        leftItem.data.shape = secondShape;

                        leftID = items->next_item_id;
                        leftCreated =
                            itemPoolCreate(items, &leftItem);
                    }
                    else if (rightCreated)
                    {
                        leftCreated = 1;
                    }

                    if (rightCreated && leftCreated)
                    {
                        if (itemPoolRemove(items, sourceID))
                        {
                            state->pending_right = rightID;
                            state->pending_left = leftID;

                            input->item_id = 0;
                            input->progress = 0;
                        }
                        else
                        {
                            if (rightID != 0)
                                itemPoolRemove(items, rightID);

                            if (leftID != 0)
                                itemPoolRemove(items, leftID);
                        }
                    }
                    else
                    {
                        if (rightID != 0)
                            itemPoolRemove(items, rightID);

                        if (leftID != 0)
                            itemPoolRemove(items, leftID);
                    }
                }
            }
        }
        if (state->pending_right == 0 &&
            state->pending_left == 0)
            continue;

        int rightX;
        int rightY;
        int leftX;
        int leftY;

        machineGetDualOutputPositions(
            building,
            &rightX,
            &rightY,
            &leftX,
            &leftY
        );

        if (state->pending_right != 0)
        {
            if (beltInsertItem(
                belts,
                rightX,
                rightY,
                state->pending_right))
            {
                state->pending_right = 0;
            }
        }

        if (state->pending_left != 0)
        {
            if (beltInsertItem(
                belts,
                leftX,
                leftY,
                state->pending_left))
            {
                state->pending_left = 0;
            }
        }
    }
}
