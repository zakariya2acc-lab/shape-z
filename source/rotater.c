
#include "rotater.h"

#include "shape_operations.h"
#include "belt_simulation.h"

static RotaterState *findRotater(
    RotaterSystem *system,
    unsigned short building_id
)
{
    for (int i = 0; i < MAX_ROTATERS; i++)
    {
        RotaterState *state = &system->rotaters[i];

        if (state->active &&
            state->building_id == building_id)
            return state;
    }

    return 0;
}

static RotaterState *getRotater(
    RotaterSystem *system,
    unsigned short building_id
)
{
    RotaterState *state =
        findRotater(system, building_id);

    if (state != 0)
        return state;

    for (int i = 0; i < MAX_ROTATERS; i++)
    {
        state = &system->rotaters[i];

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

void rotaterInit(RotaterSystem *system)
{
    if (system == 0)
        return;

    for (int i = 0; i < MAX_ROTATERS; i++)
    {
        system->rotaters[i].building_id = 0;
        system->rotaters[i].pending_item = 0;
        system->rotaters[i].active = 0;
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
        case BELT_UP:
            (*y)++;
            break;

        case BELT_RIGHT:
            (*x)--;
            break;

        case BELT_DOWN:
            (*y)--;
            break;

        case BELT_LEFT:
            (*x)++;
            break;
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

static int findItemBelt(
    BeltSystem *belts,
    int x,
    int y
)
{
    for (int i = 0; i < MAX_BELT_SEGMENTS; i++)
    {
        BeltSegment *segment = &belts->segments[i];

        if (segment->active &&
            segment->x == x &&
            segment->y == y &&
            segment->item_id != 0)
        {
            return i;
        }
    }

    return -1;
}

void rotaterUpdate(
    RotaterSystem *system,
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
            building->type != BUILDING_ROTATER)
            continue;

        RotaterState *state =
            getRotater(system, building->id);

        if (state == 0)
            continue;

        if (state->pending_item == 0)
        {
            int inputX;
            int inputY;

            getInputPosition(
                building,
                &inputX,
                &inputY
            );

            int inputIndex =
                findItemBelt(belts, inputX, inputY);

            if (inputIndex < 0)
                continue;

            BeltSegment *input =
                &belts->segments[inputIndex];

            unsigned int itemID = input->item_id;

            Item *item = itemPoolGet(items, itemID);

            if (item == 0 ||
                item->type != ITEM_SHAPE)
                continue;

            ShapeData rotatedShape;

            if (!shapeRotateCW(
                &item->data.shape,
                &rotatedShape))
                continue;

            item->data.shape = rotatedShape;

            state->pending_item = itemID;

            input->item_id = 0;
            input->progress = 0;
        }

        int outputX;
        int outputY;

        getOutputPosition(
            building,
            &outputX,
            &outputY
        );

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
