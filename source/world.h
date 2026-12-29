#ifndef WORLD_H
#define WORLD_H

#include "shape.h"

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
#define WORLD_FLOOR_VARIANTS 4

typedef struct { int x; int y; } WorldPosition;

typedef enum {
    WORLD_TILE_FLOOR = 0,
    WORLD_TILE_SHAPE_SOURCE,
    WORLD_TILE_COLOR_SOURCE
} WorldTileType;

typedef enum {
    WORLD_RESOURCE_NONE = 0,
    WORLD_RESOURCE_SHAPE,
    WORLD_RESOURCE_COLOR
} WorldResourceType;

typedef struct {
    unsigned int seed;
    WorldPosition camera;
    unsigned char zoom;
} WorldState;

int worldIsInside(int x, int y);
void worldInit(WorldState *world, unsigned int seed);
WorldTileType worldGetTileType(const WorldState *world, int x, int y);
WorldResourceType worldGetResourceAt(const WorldState *world, int x, int y, unsigned char *resource_index);
int worldGetShapeAt(const WorldState *world, int x, int y, ShapeData *shape);
int worldGetColorAt(const WorldState *world, int x, int y, ShapeColor *color);
unsigned char worldGetTileVariant(const WorldState *world, int x, int y);
int worldScreenToCell(const WorldState *world, int screenX, int screenY, WorldPosition *position);
int worldCellToScreen(const WorldState *world, int cellX, int cellY, int *screenX, int *screenY);
void worldMoveCamera(WorldState *world, int dx, int dy);
void worldSetZoom(WorldState *world, int zoom);

#endif
