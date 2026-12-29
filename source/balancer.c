
#include "balancer.h"

#include "machine_ports.h"
#include "belt_simulation.h"

static BalancerState *getBalancer(
    BalancerSystem *system,
    unsigned short building_id
)
{
    for (int i = 0; i < MAX_BALANCERS; i++)
    {
        BalancerState *state = &system->balancers[i];

        if (state->active &&
            state->building_id == building_id)
            return state;
    }

    for (int i = 0; i < MAX_BALANCERS; i++)
    {
        BalancerState *state = &system->balancers[i];

        if (!state->active)
        {
            state->building_id = building_id;
            state->pending_item = 0;
            state->next_output = 0;
            state->active = 1;
            return state;
        }
    }

    return 0;
}

void balancerInit(BalancerSystem *system)
{
    if (system == 0)
        return;

    for (int i = 0; i < MAX_BALANCERS; i++)
    {
        system->balancers[i].building_id = 0;
        system->balancers[i].pending_item = 0;
        system->balancers[i].next_output = 0;
        system->balancers[i].active = 0;
    }
}

static int takeItem(
    BeltSystem *belts,
    ItemPool *items,
    int x,
    int y,
    unsigned int *itemID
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

        if (item == 0 || !itemIsValid(item))
        {
            if (item != 0)
                itemPoolRemove(items, segment->item_id);

            segment->item_id = 0;
            segment->progress = 0;
            continue;
        }

        *itemID = segment->item_id;
        segment->item_id = 0;
        segment->progress = 0;

        return 1;
    }

    return 0;
}

void balancerUpdate(
    BalancerSystem *system,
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
            building->type != BUILDING_BALANCER)
            continue;

        BalancerState *state =
            getBalancer(system, building->id);

        if (state == 0)
            continue;

        int input1X;
        int input1Y;
        int input2X;
        int input2Y;
        int output1X;
        int output1Y;
        int output2X;
        int output2Y;

        /* A balancer merges either input lane, then distributes items
           across both output lanes in alternating order. */
        machineGetDualInputPositions(
            building,
            &input1X, &input1Y,
            &input2X, &input2Y
        );

        machineGetDualOutputPositions(
            building,
            &output1X,
            &output1Y,
            &output2X,
            &output2Y
        );

        if (state->pending_item == 0)
        {
            unsigned int itemID = 0;

            if (!takeItem(
                belts, items, input1X, input1Y, &itemID) &&
                !takeItem(
                belts, items, input2X, input2Y, &itemID))
                continue;

            state->pending_item = itemID;
        }

        int usedOutput = state->next_output & 1;
        int outputX;
        int outputY;

        if (usedOutput == 0)
        {
            outputX = output1X;
            outputY = output1Y;
        }
        else
        {
            outputX = output2X;
            outputY = output2Y;
        }

        if (!beltInsertItem(
            belts,
            outputX,
            outputY,
            state->pending_item))
        {
            usedOutput ^= 1;

            if (usedOutput == 0)
            {
                outputX = output1X;
                outputY = output1Y;
            }
            else
            {
                outputX = output2X;
                outputY = output2Y;
            }

            if (!beltInsertItem(
                belts,
                outputX,
                outputY,
                state->pending_item))
                continue;
        }

        state->pending_item = 0;
        state->next_output = usedOutput ^ 1;
    }
}
