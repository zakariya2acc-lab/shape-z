
#include "cutter.h"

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

static void getOutputPositions(
    const Building *building,
    int *rightX,
    int *rightY,
    int *leftX,
    int *leftY
)
{
    *rightX = building->x;
    *rightY = building->y;
    *leftX = building->x;
    *leftY = building->y;

    switch (building->rotation & 3)
    {
        case BELT_UP:
            (*rightY)--;
            (*leftY)--;
            (*rightX)++;
            (*leftX)--;
            break;

        case BELT_RIGHT:
            (*rightX)++;
            (*leftX)++;
            (*rightY)--;
            (*leftY)++;
            break;

        case BELT_DOWN:
            (*rightY)++;
            (*leftY)++;
            (*rightX)--;
            (*leftX)++;
            break;

        case BELT_LEFT:
            (*rightX)--;
            (*leftX)--;
            (*rightY)++;
            (*leftY)--;
            break;
    }
}

static int sendOutput(
    ItemPool *items,
    BeltSystem *belts,
    unsigned int item_id,
    int x,
    int y
)
{
    if (item_id == 0)
        return 1;

    if (!beltInsertItem(belts, x, y, item_id))
        return 0;

    return 1;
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

        int inputX = building->x;
        int inputY = building->y;

        switch (building->rotation & 3)
        {
            case BELT_UP:
                inputY++;
                break;

            case BELT_RIGHT:
                inputX--;
                break;

            case BELT_DOWN:
                inputY--;
                break;

            case BELT_LEFT:
                inputX++;
                break;
        }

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

            Item *source =
                itemPoolGet(items, input->item_id);

            if (source != 0 &&
                source->type == ITEM_SHAPE)
            {
                ShapeData rightShape;
                ShapeData leftShape;

                if (shapeCut(
                    &source->data.shape,
                    &rightShape,
                    &leftShape))
                {
                    Item rightItem;
                    Item leftItem;

                    itemInit(&rightItem);
                    itemInit(&leftItem);

                    rightItem.type = ITEM_SHAPE;
                    leftItem.type = ITEM_SHAPE;

                    rightItem.data.shape = rightShape;
                    leftItem.data.shape = leftShape;

                    int rightCreated =
                        itemPoolCreate(items, &rightItem);

                    int leftCreated =
                        itemPoolCreate(items, &leftItem);

                    if (rightCreated && leftCreated)
                    {
                        state->pending_right =
                            items->next_item_id - 2;

                        state->pending_left =
                            items->next_item_id - 1;

                        itemPoolRemove(items, source->id);

                        input->item_id = 0;
                        input->progress = 0;
                    }
                    else
                    {
                        if (rightCreated)
                            itemPoolRemove(
                                items,
                                items->next_item_id - 1
                            );

                        if (leftCreated)
                            itemPoolRemove(
                                items,
                                items->next_item_id - 1
                            );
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

        getOutputPositions(
            building,
            &rightX,
            &rightY,
            &leftX,
            &leftY
        );

        if (state->pending_right != 0)
        {
            if (sendOutput(
                items,
                belts,
                state->pending_right,
                rightX,
                rightY))
            {
                state->pending_right = 0;
            }
        }

        if (state->pending_left != 0)
        {
            if (sendOutput(
                items,
                belts,
                state->pending_left,
                leftX,
                leftY))
            {
                state->pending_left = 0;
            }
        }
    }
}
