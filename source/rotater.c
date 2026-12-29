
#include "rotater.h"

#include "machine_ports.h"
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
    ItemPool *items,
    unsigned char rotation_mode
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

            machineGetInputPosition(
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
            int rotated = 0;

            switch (rotation_mode % 3)
            {
                case 1:
                    rotated = shapeRotateCCW(
                        &item->data.shape, &rotatedShape);
                    break;
                case 2:
                    rotated = shapeRotate180(
                        &item->data.shape, &rotatedShape);
                    break;
                default:
                    rotated = shapeRotateCW(
                        &item->data.shape, &rotatedShape);
                    break;
            }

            if (!rotated)
                continue;

            item->data.shape = rotatedShape;

            state->pending_item = itemID;

            input->item_id = 0;
            input->progress = 0;
        }

        int outputX;
        int outputY;

        machineGetOutputPosition(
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
