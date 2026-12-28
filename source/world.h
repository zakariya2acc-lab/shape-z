#ifndef WORLD_H
#define WORLD_H

#define WORLD_WIDTH 256
#define WORLD_HEIGHT 256

#define CELL_SIZE 16

#define WORLD_CHUNK_SIZE 16
#define WORLD_CHUNKS_X 16
#define WORLD_CHUNKS_Y 16

typedef struct {
    int x;
    int y;
} WorldPosition;

typedef struct {
    unsigned int seed;
    WorldPosition camera;
    unsigned char zoom;
} WorldState;
void worldInit(WorldState *world, unsigned int seed);
#endif