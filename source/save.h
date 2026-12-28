#ifndef SAVE_H
#define SAVE_H

#define SAVE_SLOT_COUNT 3

typedef struct {
    unsigned int seed;
    unsigned char occupied;
    unsigned int playtime;
} SaveSlot;

typedef struct {
    SaveSlot slots[SAVE_SLOT_COUNT];
} SaveManager;

void saveInit(SaveManager *manager);
int saveSlotExists(SaveManager *manager, int slot);
int saveDeleteSlot(SaveManager *manager, int slot);

#endif