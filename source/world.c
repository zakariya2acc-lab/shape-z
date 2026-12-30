#include "world.h"

static int clampValue(int value, int minimum, int maximum)
{
    if (value < minimum) return minimum;
    if (value > maximum) return maximum;
    return value;
}

static unsigned int worldHash(unsigned int seed, int x, int y)
{
    unsigned int value = seed;
    value ^= (unsigned int)x * 374761393u;
    value ^= (unsigned int)y * 668265263u;
    value = (value ^ (value >> 13)) * 1274126177u;
    value ^= value >> 16;
    return value;
}

int worldIsInside(int x, int y)
{
    return x >= 0 && x < WORLD_WIDTH && y >= 0 && y < WORLD_HEIGHT;
}

void worldInit(WorldState *world, unsigned int seed)
{
    if (world == 0) return;
    world->seed = seed;
    /* Frame the starting circle deposit and Hub together on screen. */
    world->camera.x = WORLD_WIDTH / 2;
    world->camera.y = WORLD_HEIGHT / 2;
    world->zoom = 1;
}

/*
 * Build organic resource patches from overlapping deterministic ellipses.
 * This follows the original Shapez map-chunk approach: a patch is composed
 * from several jittered circles instead of a rigid square of resource tiles.
 */
static int resourcePatchContains(
    const WorldState *world,
    int patchIndex,
    int x,
    int y,
    int centerX,
    int centerY
)
{
    for (int circle = 0; circle < 5; circle++)
    {
        unsigned int jitter = worldHash(
            world->seed,
            patchIndex * 29 + circle * 7 + 3,
            patchIndex * 11 + circle * 13 + 5
        );

        int offsetRange = 2 - circle / 2;
        int offsetX = (int)(jitter % (unsigned int)(offsetRange * 2 + 1))
                      - offsetRange;
        int offsetY = (int)((jitter >> 8) %
                      (unsigned int)(offsetRange * 2 + 1)) - offsetRange;
        int radius = 2 + ((jitter >> 16) & 1);
        int dx = x - (centerX + offsetX);
        int dy = y - (centerY + offsetY);

        /* Slightly stretched ellipses create the natural patch outline. */
        if (dx * dx * 4 + dy * dy * 5 <= radius * radius * 4)
            return 1;
    }

    return 0;
}

/* Nineteen seed-based organic patches: twelve shape and seven color sources. */
static int findResourcePatch(const WorldState *world, int x, int y,
                             WorldResourceType *type, unsigned char *index)
{
    if (world == 0 || !worldIsInside(x, y)) return 0;

    for (int i = 0; i < 19; i++)
    {
        int column = i % 5;
        int row = i / 5;
        unsigned int jitter = worldHash(world->seed, i * 13 + 7, i * 5 + 3);
        int centerX = 26 + column * 51 + (int)(jitter % 9) - 4;
        int centerY = 28 + row * 65 + (int)((jitter >> 8) % 9) - 4;

        /* Keep the starter shape and color deposits beside the Hub. */
        if (i == 11)
        {
            centerX = 122;
            centerY = 128;
        }
        else if (i == 12)
        {
            centerX = 133;
            centerY = 128;
        }

        if (resourcePatchContains(
            world, i, x, y, centerX, centerY))
        {
            if (i < 12)
            {
                if (type) *type = WORLD_RESOURCE_SHAPE;
                if (index) *index = (unsigned char)i;
            }
            else
            {
                if (type) *type = WORLD_RESOURCE_COLOR;
                if (index) *index = (unsigned char)(i - 12);
            }
            return 1;
        }
    }
    return 0;
}

WorldResourceType worldGetResourceAt(const WorldState *world, int x, int y,
                                     unsigned char *resource_index)
{
    WorldResourceType type = WORLD_RESOURCE_NONE;
    if (!findResourcePatch(world, x, y, &type, resource_index))
        return WORLD_RESOURCE_NONE;
    return type;
}

WorldTileType worldGetTileType(const WorldState *world, int x, int y)
{
    WorldResourceType resource = worldGetResourceAt(world, x, y, 0);
    if (resource == WORLD_RESOURCE_SHAPE) return WORLD_TILE_SHAPE_SOURCE;
    if (resource == WORLD_RESOURCE_COLOR) return WORLD_TILE_COLOR_SOURCE;
    return WORLD_TILE_FLOOR;
}

int worldGetShapeAt(const WorldState *world, int x, int y, ShapeData *shape)
{
    unsigned char index = 0;
    if (shape == 0 ||
        worldGetResourceAt(world, x, y, &index) != WORLD_RESOURCE_SHAPE)
        return 0;

    shapeInit(shape);
    shape->layer_count = 1;

    /* Twelve source variants: four base geometries in three quadrant patterns. */
    /* The starter field makes the first original-style circle order. */
    unsigned char geometry = index == 11
        ? SHAPE_CIRCLE
        : (unsigned char)((index % 4) + 1);
    unsigned char pattern = (unsigned char)(index / 4);
    unsigned char mask = pattern == 0 ? 0x1 : (pattern == 1 ? 0x5 : 0xF);

    for (int part = 0; part < SHAPE_QUADRANTS; part++)
    {
        if (mask & (1u << part))
        {
            shape->layer[0].part[part].shape = geometry;
            shape->layer[0].part[part].color = COLOR_UNCOLORED;
        }
    }
    return 1;
}

int worldGetColorAt(const WorldState *world, int x, int y, ShapeColor *color)
{
    static const ShapeColor colors[7] = {
        COLOR_RED, COLOR_GREEN, COLOR_BLUE, COLOR_YELLOW,
        COLOR_PURPLE, COLOR_CYAN, COLOR_WHITE
    };
    unsigned char index = 0;
    if (color == 0 ||
        worldGetResourceAt(world, x, y, &index) != WORLD_RESOURCE_COLOR ||
        index >= 7)
        return 0;
    *color = colors[index];
    return 1;
}

unsigned char worldGetTileVariant(const WorldState *world, int x, int y)
{
    if (world == 0 || !worldIsInside(x, y)) return 0;
    /* Large seed-based terrain zones instead of noisy one-cell speckles. */
    return (unsigned char)(worldHash(world->seed, x / 7, y / 7) % WORLD_FLOOR_VARIANTS);
}

int worldScreenToCell(const WorldState *world, int screenX, int screenY, WorldPosition *position)
{
    if (world == 0 || position == 0) return 0;
    if (screenX < 0 || screenX >= SCREEN_WIDTH || screenY < 0 || screenY >= SCREEN_HEIGHT) return 0;
    int zoom = clampValue(world->zoom, MIN_ZOOM, MAX_ZOOM);
    int cellPixels = CELL_SIZE * zoom;
    int offsetX = screenX - SCREEN_WIDTH / 2;
    int offsetY = screenY - SCREEN_HEIGHT / 2;
    int cellOffsetX = offsetX / cellPixels;
    int cellOffsetY = offsetY / cellPixels;
    if (offsetX < 0 && offsetX % cellPixels != 0) cellOffsetX--;
    if (offsetY < 0 && offsetY % cellPixels != 0) cellOffsetY--;
    position->x = world->camera.x + cellOffsetX;
    position->y = world->camera.y + cellOffsetY;
    return worldIsInside(position->x, position->y);
}

int worldCellToScreen(const WorldState *world, int cellX, int cellY, int *screenX, int *screenY)
{
    if (world == 0 || screenX == 0 || screenY == 0 || !worldIsInside(cellX, cellY)) return 0;
    int zoom = clampValue(world->zoom, MIN_ZOOM, MAX_ZOOM);
    int cellPixels = CELL_SIZE * zoom;
    *screenX = SCREEN_WIDTH / 2 + (cellX - world->camera.x) * cellPixels;
    *screenY = SCREEN_HEIGHT / 2 + (cellY - world->camera.y) * cellPixels;
    return 1;
}

void worldMoveCamera(WorldState *world, int dx, int dy)
{
    if (world == 0) return;
    world->camera.x += dx;
    world->camera.y += dy;
    int zoom = clampValue(world->zoom, MIN_ZOOM, MAX_ZOOM);
    int visibleWidth = SCREEN_WIDTH / (CELL_SIZE * zoom);
    int visibleHeight = SCREEN_HEIGHT / (CELL_SIZE * zoom);
    int halfWidth = visibleWidth / 2;
    int halfHeight = visibleHeight / 2;
    world->camera.x = clampValue(world->camera.x, halfWidth, WORLD_WIDTH - halfWidth - 1);
    world->camera.y = clampValue(world->camera.y, halfHeight, WORLD_HEIGHT - halfHeight - 1);
}

void worldSetZoom(WorldState *world, int zoom)
{
    if (world == 0) return;
    world->zoom = (unsigned char)clampValue(zoom, MIN_ZOOM, MAX_ZOOM);
    worldMoveCamera(world, 0, 0);
}
