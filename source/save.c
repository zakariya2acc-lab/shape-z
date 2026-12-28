#include "save.h"

void saveInit(SaveManager *manager)
{
    if (manager == 0)
        return;

    for (int i = 0; i < SAVE_SLOT_COUNT; i++)
    {
        manager->slots[i].seed = 0;
        manager->slots[i].occupied = 0;
        manager->slots[i].playtime = 0;
    }
}

int saveSlotExists(SaveManager *manager, int slot)
{
    if (manager == 0 || slot < 0 || slot >= SAVE_SLOT_COUNT)
        return 0;

    return manager->slots[slot].occupied;
}

int saveDeleteSlot(SaveManager *manager, int slot)
{
    if (manager == 0 || slot < 0 || slot >= SAVE_SLOT_COUNT)
        return 0;

    manager->slots[slot].seed = 0;
    manager->slots[slot].occupied = 0;
    manager->slots[slot].playtime = 0;

    return 1;
}