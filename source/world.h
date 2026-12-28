#ifndef WORLD_H
#define WORLD_H

#define WORLD_WIDTH 256
#define WORLD_HEIGHT 256

#define CELL_SIZE 16

#define WORLD_CHUNK_SIZE 16
#define WORLD_CHUNKS_X 16
#define WORLD_CHUNKS_Y 16

#define SCREEN_WIDTH 256
#define SCREEN_HEIGHT 192

#define MIN_ZOOM 1
#define MAX_ZOOM 3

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

int worldScreenToCell(
    const WorldState *world,
    int screenX,
    int screenY,
    WorldPosition *position
);

void worldMoveCamera(
    WorldState *world,
    int dx,
    int dy
);

void worldSetZoom(
    WorldState *world,
    int zoom
);

#endif