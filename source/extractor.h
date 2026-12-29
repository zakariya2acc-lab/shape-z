#ifndef EXTRACTOR_H
#define EXTRACTOR_H

#include "factory.h"
#include "belt.h"
#include "item_pool.h"

#define MAX_EXTRACTORS MAX_BUILDINGS

typedef struct {
    unsigned short building_id;
    unsigned int elapsed_ms;
    unsigned char active;
} ExtractorTimer;

typedef struct { ExtractorTimer timers[MAX_EXTRACTORS]; } ExtractorSystem;

void extractorInit(ExtractorSystem *system);
void extractorUpdate(ExtractorSystem *system, const WorldState *world,
                     const Factory *factory, BeltSystem *belts,
                     ItemPool *items, unsigned int *shapes_extracted,
                     unsigned int *colors_extracted, unsigned int delta_time);

#endif
