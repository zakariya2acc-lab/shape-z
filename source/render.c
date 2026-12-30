
#include <nds.h>
#include <string.h>

#include "render.h"
#include "hub_sprite.h"
#include "machine_sprites.h"
#include "belt_sprites.h"
#include "belt_simulation.h"
#include "world.h"
#include "hub.h"
#include "shape_code.h"

#define TILE_BYTES 64
#define MAP_WIDTH 32
#define MAP_HEIGHT 32

#define TILE_FLOOR 1
#define TILE_GRID 5
#define TILE_CORNER 9
#define TILE_PLAIN 13
#define TILE_SHAPE_SOURCE 17
#define TILE_SHAPE_VARIANT_COUNT 4
#define TILE_COLOR_SOURCE 33
#define RESOURCE_COLOR_COUNT 7
#define TILE_SUBTILE_COUNT 4

#define MACHINE_COUNT 8
#define FIRST_MACHINE_SPRITE 1
#define PREVIEW_SPRITE (SPRITE_COUNT - 1)
#define ITEM_COLOR_COUNT 9
#define ITEM_RENDER_CAPACITY 24
#define MAX_RENDERED_BELTS 64
#define MAX_RENDERED_MACHINES 32

static int factoryBg;
static u16 *hubGfx;
static u16 *hubTargetGfx;
static char lastHubTargetCode[40];
static u16 *trashGfx;
static u16 *trashPreviewGfx;
static u16 *tunnelGfx[4];
static u16 *tunnelPreviewGfx[4];
static u8 *factoryPixels;

static u16 *machineGfx[MACHINE_COUNT][4];
static u16 *previewGfx[MACHINE_COUNT][4];
static u16 *itemGfx[ITEM_RENDER_CAPACITY];
static u16 *beltLeftGfx[4];
static u16 *beltRightGfx[4];
static u16 *beltAnimatedGfx[4];
static unsigned int beltAnimationTick;
static unsigned int beltAnimationFrame;

/* The world layer is static between camera moves. */
static int cachedCameraX = -1;
static int cachedCameraY = -1;
static unsigned int cachedWorldSeed = 0;

typedef struct
{
    const u16 *pixels;
    int width;
    int height;
} MachineImage;

static const MachineImage machineImages[MACHINE_COUNT] =
{
    { extractorPixels, EXTRACTOR_WIDTH, EXTRACTOR_HEIGHT },
    { beltForwardPixels0, BELT_FORWARD_WIDTH, BELT_FORWARD_HEIGHT },
    { cutterPixels, CUTTER_WIDTH, CUTTER_HEIGHT },
    { rotaterPixels, ROTATER_WIDTH, ROTATER_HEIGHT },
    { painterPixels, PAINTER_WIDTH, PAINTER_HEIGHT },
    { mixerPixels, MIXER_WIDTH, MIXER_HEIGHT },
    { stackerPixels, STACKER_WIDTH, STACKER_HEIGHT },
    { balancerPixels, BALANCER_WIDTH, BALANCER_HEIGHT }
};

static const u16 itemColors[ITEM_COLOR_COUNT] =
{
    RGB15(20, 20, 20),
    RGB15(31, 3, 3),
    RGB15(3, 31, 3),
    RGB15(3, 3, 31),
    RGB15(31, 27, 2),
    RGB15(25, 3, 31),
    RGB15(2, 27, 31),
    RGB15(31, 31, 31),
    RGB15(22, 22, 22)
};

static void createTerrainTile(
    u8 *tiles,
    int tileNumber,
    int quadrant,
    int variant
)
{
    static const unsigned char basePalette[4] = {1, 5, 6, 2};
    u8 *tile = tiles + tileNumber * TILE_BYTES;
    int base = basePalette[variant & 3];
    int offsetX = (quadrant & 1) * 8;
    int offsetY = (quadrant >> 1) * 8;

    for (int y = 0; y < 8; y++)
    {
        for (int x = 0; x < 8; x++)
        {
            int fullX = offsetX + x;
            int fullY = offsetY + y;
            int color = base;

            /* Four terrain families use distinct surface patterns. */
            if (fullX == 15 || fullY == 15)
                color = 2;
            else if (variant == 0 &&
                     ((fullX * 3 + fullY * 5) % 19) == 0)
                color = 5;
            else if (variant == 1 &&
                     ((fullX + fullY) % 8) == 0)
                color = 2;
            else if (variant == 2 &&
                     ((fullX * 5 + fullY * 3) % 13) == 0)
                color = 2;
            else if (variant == 3 &&
                     ((fullX - fullY + 32) % 9) == 0)
                color = 5;

            tile[y * 8 + x] = (u8)color;
        }
    }
}

static void createShapeResourceTile(
    u8 *tiles,
    int tileNumber,
    int quadrant,
    int shapeType
)
{
    u8 *tile = tiles + tileNumber * TILE_BYTES;

    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++)
        {
            int fullX = (quadrant & 1) * 8 + x;
            int fullY = (quadrant >> 1) * 8 + y;
            int dx = fullX - 7;
            int dy = fullY - 7;
            int ax = dx < 0 ? -dx : dx;
            int ay = dy < 0 ? -dy : dy;
            int mark = 0;

            switch (shapeType)
            {
                case SHAPE_CIRCLE:
                    mark = dx * dx + dy * dy <= 49;
                    break;

                case SHAPE_RECTANGLE:
                    mark = fullX >= 2 && fullX <= 13 &&
                           fullY >= 2 && fullY <= 13;
                    break;

                case SHAPE_WINDMILL:
                    mark = (ax <= 2 && ay <= 7) ||
                           (ay <= 2 && ax <= 7);
                    break;

                case SHAPE_STAR:
                default:
                    mark = (ax + ay <= 8) &&
                           (ax <= 2 || ay <= 2);
                    break;
            }

            /* The warm ground patch and its gold shape mark. */
            tile[y * 8 + x] = mark ? 3 : 5;
        }
}

static void createResourceTile(
    u8 *tiles,
    int tileNumber,
    int paletteIndex,
    int quadrant
)
{
    u8 *tile = tiles + tileNumber * TILE_BYTES;

    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++)
        {
            int fullX = (quadrant & 1) * 8 + x;
            int fullY = (quadrant >> 1) * 8 + y;
            int dx = fullX - 7;
            int dy = fullY - 7;

            int distance = dx * dx + dy * dy;
            int mark = paletteIndex == 3
                ? ((fullX + fullY >= 11 && fullX + fullY <= 17 &&
                    fullX - fullY >= -7 && fullX - fullY <= 7) ||
                   (fullX == 7 && fullY == 7))
                : (distance >= 20 && distance <= 42) ||
                  (fullX >= 6 && fullX <= 9 &&
                   fullY >= 6 && fullY <= 9);
            int depositBase = (paletteIndex == 3) ? 5 : 6;
            tile[y * 8 + x] = mark ? paletteIndex : depositBase;
        }
}

static void rotatePixels(
    const u16 *source,
    int sourceWidth,
    int sourceHeight,
    int rotation,
    u16 *destination
)
{
    int destinationWidth =
        (rotation & 1) ? sourceHeight : sourceWidth;

    for (int y = 0; y < sourceHeight; y++)
    {
        for (int x = 0; x < sourceWidth; x++)
        {
            int dx;
            int dy;

            switch (rotation)
            {
                case 1:
                    dx = sourceHeight - 1 - y;
                    dy = x;
                    break;

                case 2:
                    dx = sourceWidth - 1 - x;
                    dy = sourceHeight - 1 - y;
                    break;

                case 3:
                    dx = y;
                    dy = sourceWidth - 1 - x;
                    break;

                default:
                    dx = x;
                    dy = y;
                    break;
            }

            destination[dy * destinationWidth + dx] =
                source[y * sourceWidth + x];
        }
    }
}

static void darkenPreview(
    u16 *pixels,
    int count
)
{
    for (int i = 0; i < count; i++)
    {
        u16 pixel = pixels[i];

        if (!(pixel & 0x8000))
            continue;

        int red = pixel & 31;
        int green = (pixel >> 5) & 31;
        int blue = (pixel >> 10) & 31;

        red /= 2;
        green /= 2;
        blue /= 2;

        pixels[i] =
            0x8000 |
            red |
            (green << 5) |
            (blue << 10);
    }
}

static void prepareMachineSprites(void)
{
    for (int machine = 0; machine < MACHINE_COUNT; machine++)
    {
        int sourceWidth = machineImages[machine].width;
        int sourceHeight = machineImages[machine].height;

        for (int rotation = 0; rotation < 4; rotation++)
        {
            int width =
                (rotation & 1) ? sourceHeight : sourceWidth;

            int height =
                (rotation & 1) ? sourceWidth : sourceHeight;

            SpriteSize size =
                oamDimensionsToSize(width, height);

            if (size == SpriteSize_Invalid)
                continue;

            machineGfx[machine][rotation] =
                oamAllocateGfx(
                    &oamSub,
                    size,
                    SpriteColorFormat_Bmp
                );

            previewGfx[machine][rotation] =
                oamAllocateGfx(
                    &oamSub,
                    size,
                    SpriteColorFormat_Bmp
                );

            if (machineGfx[machine][rotation] != NULL)
            {
                rotatePixels(
                    machineImages[machine].pixels,
                    sourceWidth,
                    sourceHeight,
                    rotation,
                    machineGfx[machine][rotation]
                );
            }

            if (previewGfx[machine][rotation] != NULL)
            {
                rotatePixels(
                    machineImages[machine].pixels,
                    sourceWidth,
                    sourceHeight,
                    rotation,
                    previewGfx[machine][rotation]
                );

                darkenPreview(
                    previewGfx[machine][rotation],
                    width * height
                );
            }
        }
    }
}

static void prepareItemSprites(void)
{
    for (int slot = 0; slot < ITEM_RENDER_CAPACITY; slot++)
    {
        itemGfx[slot] = oamAllocateGfx(
            &oamSub,
            SpriteSize_16x16,
            SpriteColorFormat_Bmp
        );
    }
}

/* Original Shapez left/right conveyor corner sprites, rotated for all travel directions. */
/* Original Shapez turning belts use their own 14-frame animations. */
static void prepareBeltCornerSprites(void)
{
    for (int rotation = 0; rotation < 4; rotation++)
    {
        beltLeftGfx[rotation] = oamAllocateGfx(
            &oamSub, SpriteSize_16x16, SpriteColorFormat_Bmp);
        beltRightGfx[rotation] = oamAllocateGfx(
            &oamSub, SpriteSize_16x16, SpriteColorFormat_Bmp);

        if (beltLeftGfx[rotation] != NULL)
            rotatePixels(beltLeftFrames[0], 16, 16, rotation,
                         beltLeftGfx[rotation]);

        if (beltRightGfx[rotation] != NULL)
            rotatePixels(beltRightFrames[0], 16, 16, rotation,
                         beltRightGfx[rotation]);
    }
}

static void prepareBeltAnimationSprites(void)
{
    beltAnimationFrame = 0;
    beltAnimationTick = 0;

    for (int rotation = 0; rotation < 4; rotation++)
    {
        beltAnimatedGfx[rotation] = oamAllocateGfx(
            &oamSub, SpriteSize_16x16, SpriteColorFormat_Bmp);

        if (beltAnimatedGfx[rotation] != NULL)
            rotatePixels(beltForwardFrames[0], 16, 16, rotation,
                         beltAnimatedGfx[rotation]);
    }
}

static void updateBeltAnimation(void)
{
    beltAnimationTick++;
    if (beltAnimationTick < 4)
        return;

    beltAnimationTick = 0;
    beltAnimationFrame =
        (beltAnimationFrame + 1) % BELT_ANIM_FRAME_COUNT;

    for (int rotation = 0; rotation < 4; rotation++)
    {
        if (beltAnimatedGfx[rotation] != NULL)
            rotatePixels(beltForwardFrames[beltAnimationFrame],
                16, 16, rotation, beltAnimatedGfx[rotation]);

        if (beltLeftGfx[rotation] != NULL)
            rotatePixels(beltLeftFrames[beltAnimationFrame],
                16, 16, rotation, beltLeftGfx[rotation]);

        if (beltRightGfx[rotation] != NULL)
            rotatePixels(beltRightFrames[beltAnimationFrame],
                16, 16, rotation, beltRightGfx[rotation]);
    }
}

static int shapePixelInside(
    unsigned char shape,
    int x,
    int y,
    int layerInset
)
{
    if (x < layerInset || x > 7 - layerInset ||
        y < layerInset || y > 7 - layerInset)
        return 0;

    int dx = x * 2 - 7;
    int dy = y * 2 - 7;
    int ax = dx < 0 ? -dx : dx;
    int ay = dy < 0 ? -dy : dy;

    switch (shape)
    {
        case SHAPE_CIRCLE:
            return dx * dx + dy * dy <= 45 - layerInset * 12;

        case SHAPE_RECTANGLE:
            return x >= 1 + layerInset &&
                   x <= 6 - layerInset &&
                   y >= 1 + layerInset &&
                   y <= 6 - layerInset;

        case SHAPE_WINDMILL:
            return (ax <= 2 + layerInset && ay <= 6 - layerInset) ||
                   (ay <= 2 + layerInset && ax <= 6 - layerInset);

        case SHAPE_STAR:
            return ax + ay <= 8 - layerInset * 2 &&
                   (ax <= 2 + layerInset || ay <= 2 + layerInset);

        default:
            return 0;
    }
}

/* Shapez pieces are quadrants of one 16x16 shape, not four mini-shapes. */
static int shapePixelInsideItem(
    unsigned char shape,
    int x,
    int y,
    int layerInset
)
{
    if (x < layerInset || x > 15 - layerInset ||
        y < layerInset || y > 15 - layerInset)
        return 0;

    int dx = x * 2 - 15;
    int dy = y * 2 - 15;
    int ax = dx < 0 ? -dx : dx;
    int ay = dy < 0 ? -dy : dy;

    switch (shape)
    {
        case SHAPE_CIRCLE:
            return dx * dx + dy * dy <=
                   (15 - layerInset * 2) * (15 - layerInset * 2);

        case SHAPE_RECTANGLE:
            return x >= 1 + layerInset &&
                   x <= 14 - layerInset &&
                   y >= 1 + layerInset &&
                   y <= 14 - layerInset;

        case SHAPE_WINDMILL:
            return (ax <= 3 + layerInset * 2 &&
                    ay <= 14 - layerInset * 2) ||
                   (ay <= 3 + layerInset * 2 &&
                    ax <= 14 - layerInset * 2);

        case SHAPE_STAR:
            return ax + ay <= 19 - layerInset * 3 &&
                   (ax <= 5 + layerInset ||
                    ay <= 5 + layerInset);

        default:
            return 0;
    }
}

static u16 getOpaqueItemColor(int color)
{
    if (color < 0 || color >= ITEM_COLOR_COUNT)
        color = COLOR_WHITE;
    return (u16)(0x8000 | itemColors[color]);
}

/* Draw the actual four-quadrant shape and its visible stacked layers. */
static u16 shadeItemColor(u16 color, int amount)
{
    int red = (color & 31) - amount;
    int green = ((color >> 5) & 31) - amount;
    int blue = ((color >> 10) & 31) - amount;

    if (red < 0) red = 0;
    if (green < 0) green = 0;
    if (blue < 0) blue = 0;

    return (u16)(0x8000 | RGB15(red, green, blue));
}

/* Draw readable, outlined Shapez pieces with their original quadrant layout. */
static void renderItemPixels(const Item *item, u16 *pixels)
{
    if (pixels == NULL)
        return;

    for (int i = 0; i < 16 * 16; i++)
        pixels[i] = 0;

    if (item == NULL || !itemIsValid(item))
        return;

    if (item->type == ITEM_COLOR)
    {
        u16 color = getOpaqueItemColor((int)item->data.color);
        u16 edge = shadeItemColor(color, 7);
        for (int y = 2; y <= 13; y++)
            for (int x = 2; x <= 13; x++)
            {
                int dx = x * 2 - 15;
                int dy = y * 2 - 15;
                int distance = dx * dx + dy * dy;
                if (distance <= 121)
                    pixels[y * 16 + x] =
                        distance >= 88 ? edge : color;
            }
        return;
    }

    if (item->type != ITEM_SHAPE)
        return;

    for (int layer = 0; layer < item->data.shape.layer_count; layer++)
    {
        for (int y = 0; y < 16; y++)
            for (int x = 0; x < 16; x++)
            {
                int quadrant = (y / 8) * 2 + (x / 8);
                const ShapePart *part =
                    &item->data.shape.layer[layer].part[quadrant];

                if (part->shape == SHAPE_NONE)
                    continue;

                if (!shapePixelInsideItem(
                    part->shape, x, y, layer))
                    continue;

                int edge = 0;
                if (!shapePixelInsideItem(part->shape, x - 1, y, layer) ||
                    !shapePixelInsideItem(part->shape, x + 1, y, layer) ||
                    !shapePixelInsideItem(part->shape, x, y - 1, layer) ||
                    !shapePixelInsideItem(part->shape, x, y + 1, layer))
                    edge = 1;

                u16 color = getOpaqueItemColor(part->color);
                pixels[y * 16 + x] = edge
                    ? shadeItemColor(color, 6) : color;
            }
    }
}

static void prepareTunnelSprites(void)
{
    u16 base[16 * 16];

    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++)
        {
            int dx = x - 7;
            int dy = y - 7;
            int distance = dx * dx + dy * dy;
            u16 color = 0;

            if (distance >= 20 && distance <= 48)
                color = 0x8000 | RGB15(3, 25, 31);
            else if (distance <= 12)
                color = 0x8000 | RGB15(2, 5, 10);
            else if (distance < 20)
                color = 0x8000 | RGB15(9, 15, 20);

            /* Small direction arrow, pointing out of the tunnel. */
            if ((x == 7 && y >= 3 && y <= 7) ||
                (y == 4 && x >= 5 && x <= 9) ||
                (y == 5 && (x == 5 || x == 9)))
                color = 0x8000 | RGB15(25, 29, 31);

            base[y * 16 + x] = color;
        }

    for (int rotation = 0; rotation < 4; rotation++)
    {
        tunnelGfx[rotation] = oamAllocateGfx(
            &oamSub, SpriteSize_16x16, SpriteColorFormat_Bmp);
        tunnelPreviewGfx[rotation] = oamAllocateGfx(
            &oamSub, SpriteSize_16x16, SpriteColorFormat_Bmp);

        if (tunnelGfx[rotation] != NULL)
            rotatePixels(base, 16, 16, rotation, tunnelGfx[rotation]);

        if (tunnelPreviewGfx[rotation] != NULL)
        {
            rotatePixels(base, 16, 16, rotation,
                         tunnelPreviewGfx[rotation]);
            darkenPreview(tunnelPreviewGfx[rotation], 16 * 16);
        }
    }
}

static void prepareTrashSprite(void)
{
    trashGfx = oamAllocateGfx(
        &oamSub, SpriteSize_16x16, SpriteColorFormat_Bmp);
    trashPreviewGfx = oamAllocateGfx(
        &oamSub, SpriteSize_16x16, SpriteColorFormat_Bmp);

    for (int pass = 0; pass < 2; pass++)
    {
        u16 *pixels = pass == 0 ? trashGfx : trashPreviewGfx;
        if (pixels == NULL) continue;

        u16 body = 0x8000 | (pass == 0
            ? RGB15(20, 22, 25) : RGB15(10, 11, 13));
        u16 lid = 0x8000 | (pass == 0
            ? RGB15(28, 29, 30) : RGB15(14, 14, 15));
        u16 edge = 0x8000 | (pass == 0
            ? RGB15(5, 7, 9) : RGB15(3, 4, 5));

        for (int y = 0; y < 16; y++)
            for (int x = 0; x < 16; x++)
            {
                u16 color = 0;
                if (y >= 4 && y <= 13 && x >= 4 && x <= 11)
                    color = (x == 4 || x == 11 || y == 13) ? edge : body;
                if (y >= 2 && y <= 4 && x >= 3 && x <= 12)
                    color = (y == 2 || x == 3 || x == 12) ? edge : lid;
                if (y >= 6 && y <= 11 && (x == 6 || x == 9))
                    color = lid;
                pixels[y * 16 + x] = color;
            }
    }
}

static const Item *findRenderItem(
    const ItemPool *pool,
    unsigned int id
)
{
    if (pool == NULL || id == 0)
        return NULL;

    for (int i = 0; i < MAX_ITEMS; i++)
    {
        if (pool->active[i] &&
            pool->items[i].id == id)
        {
            return &pool->items[i];
        }
    }

    return NULL;
}

/*
 * Draw the visible section of the world.
 * Each tile is selected from the world seed and
 * its absolute world coordinates.
 */
static void drawWorldCell(
    const GameState *game,
    int worldX,
    int worldY,
    int pixelBaseX,
    int pixelBaseY
)
{
    WorldResourceType resource = WORLD_RESOURCE_NONE;
    unsigned char resourceIndex = 0;
    if (worldIsInside(worldX, worldY))
        resource = worldGetResourceAt(
            &game->world, worldX, worldY, &resourceIndex);

    int geometry = 0;
    int colorIndex = 0;
    unsigned char floorVariant = 0;
    if (resource == WORLD_RESOURCE_SHAPE)
        geometry = resourceIndex == 11
            ? SHAPE_CIRCLE : (resourceIndex % 4) + 1;
    else if (resource == WORLD_RESOURCE_COLOR)
        colorIndex = (int)resourceIndex - 12;
    else if (worldIsInside(worldX, worldY))
        floorVariant = worldGetTileVariant(
            &game->world, worldX, worldY);

    for (int localY = 0; localY < 16; localY++)
        for (int localX = 0; localX < 16; localX++)
        {
            u8 color = 0;
            if (!worldIsInside(worldX, worldY))
            {
                color = 0;
            }
            else if (resource == WORLD_RESOURCE_SHAPE)
            {
                int dx = localX - 7;
                int dy = localY - 7;
                int ax = dx < 0 ? -dx : dx;
                int ay = dy < 0 ? -dy : dy;
                int inside = 0;

                if (geometry == SHAPE_CIRCLE)
                    inside = dx * dx + dy * dy <= 34;
                else if (geometry == SHAPE_RECTANGLE)
                    inside = localX >= 3 && localX <= 12 &&
                             localY >= 3 && localY <= 12;
                else if (geometry == SHAPE_WINDMILL)
                    inside = (ax <= 2 && ay <= 6) ||
                             (ay <= 2 && ax <= 6);
                else if (geometry == SHAPE_STAR)
                    inside = ax + ay <= 9 && (ax <= 3 || ay <= 3);

                /* Warm mineral bed with a clear, large shape emblem. */
                if (localX == 0 || localY == 0 ||
                    localX == 15 || localY == 15)
                    color = 4;
                else if (localX == 1 || localY == 1 ||
                         localX == 14 || localY == 14)
                    color = 3;
                else
                    color = inside ? 15 : 5;
            }
            else if (resource == WORLD_RESOURCE_COLOR)
            {
                /* Color deposits use a solid tint and a bright diagonal vein. */
                if (colorIndex < 0) colorIndex = 0;
                if (colorIndex >= RESOURCE_COLOR_COUNT)
                    colorIndex = RESOURCE_COLOR_COUNT - 1;

                if (localX == 0 || localY == 0 ||
                    localX == 15 || localY == 15)
                    color = 4;
                else if (localX == 1 || localY == 1 ||
                         localX == 14 || localY == 14)
                    color = 5;
                else if (((localX + localY) % 9) == 0 ||
                         (localX == 7 && localY >= 5 && localY <= 10))
                    color = 15;
                else
                    color = (u8)(8 + colorIndex);
            }
            else
            {
                /* Broad, calm concrete tiles; avoid noisy checkerboard terrain. */
                switch (floorVariant & 3)
                {
                    case 0: color = 1; break;
                    case 1: color = 5; break;
                    case 2: color = 6; break;
                    default: color = 7; break;
                }

                /* Fine tile seams match the original factory grid. */
                if (localX == 0 || localY == 0)
                    color = 2;
                else if ((localX == 8 && localY == 8) ||
                         (localX == 7 && localY == 8))
                    color = 4;
            }

            factoryPixels[(pixelBaseY + localY) * 256 +
                          pixelBaseX + localX] = color;
        }
}

static void updateWorldBackground(const GameState *game)
{
    if (game == NULL || factoryPixels == NULL)
        return;

    if (cachedCameraX == game->world.camera.x &&
        cachedCameraY == game->world.camera.y &&
        cachedWorldSeed == game->world.seed)
        return;

    for (int cellY = 0; cellY < 16; cellY++)
        for (int cellX = 0; cellX < 16; cellX++)
            drawWorldCell(
                game,
                game->world.camera.x - 8 + cellX,
                game->world.camera.y - 6 + cellY,
                cellX * 16,
                cellY * 16
            );

    cachedCameraX = game->world.camera.x;
    cachedCameraY = game->world.camera.y;
    cachedWorldSeed = game->world.seed;
}

void renderInit(void)
{
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_5_2D);

    vramSetBankB(VRAM_B_MAIN_SPRITE);
    vramSetBankC(VRAM_C_SUB_BG);
    vramSetBankD(VRAM_D_SUB_SPRITE);

    oamInit(&oamMain, SpriteMapping_Bmp_1D_128, false);
    hubTargetGfx = oamAllocateGfx(
        &oamMain,
        SpriteSize_32x32,
        SpriteColorFormat_Bmp
    );
    lastHubTargetCode[0] = '\0';

    factoryBg = bgInitSub(
        2,
        BgType_Bmp8,
        BgSize_B8_256x256,
        0,
        0
    );
    /* Keep the factory bitmap behind machine and item OBJ sprites. */
    bgSetPriority(factoryBg, 3);
    factoryPixels = (u8 *)BG_GFX_SUB;

    static const u16 resourcePalette[RESOURCE_COLOR_COUNT] = {
        RGB15(31, 2, 2),
        RGB15(2, 31, 5),
        RGB15(3, 4, 31),
        RGB15(31, 28, 1),
        RGB15(24, 3, 31),
        RGB15(2, 27, 31),
        RGB15(31, 31, 31)
    };

    /* Shapez-style light factory ground: neutral concrete with a fine grid. */
    BG_PALETTE_SUB[0] = RGB15(5, 6, 8);
    BG_PALETTE_SUB[1] = RGB15(22, 23, 24);
    BG_PALETTE_SUB[2] = RGB15(15, 16, 17);
    BG_PALETTE_SUB[3] = RGB15(27, 24, 13);
    BG_PALETTE_SUB[4] = RGB15(12, 13, 14);
    BG_PALETTE_SUB[5] = RGB15(20, 21, 22);
    BG_PALETTE_SUB[6] = RGB15(24, 24, 25);
    BG_PALETTE_SUB[7] = RGB15(18, 19, 20);
    for (int color = 0; color < RESOURCE_COLOR_COUNT; color++)
        BG_PALETTE_SUB[8 + color] = resourcePalette[color];
    BG_PALETTE_SUB[15] = RGB15(31, 31, 31);

    oamInit(
        &oamSub,
        SpriteMapping_Bmp_1D_128,
        false
    );

    hubGfx = oamAllocateGfx(
        &oamSub,
        SpriteSize_64x64,
        SpriteColorFormat_Bmp
    );

    if (hubGfx != NULL)
    {
        memcpy(hubGfx, hubPixels, sizeof(hubPixels));
        oamSet(
            &oamSub, 0, 96, 64, 0, 2,
            SpriteSize_64x64, SpriteColorFormat_Bmp,
            hubGfx, -1, false, false, false, false, false
        );
    }

    prepareMachineSprites();
    prepareItemSprites();
    prepareBeltCornerSprites();
    prepareBeltAnimationSprites();
    prepareTrashSprite();
    prepareTunnelSprites();

    bgShow(factoryBg);
}

static void drawHubTarget(const GameState *game)
{
    if (game == NULL || hubTargetGfx == NULL)
        return;

    const char *code = hubGetTargetCode(game->hub.shapes_delivered);
    if (code == NULL)
        return;

    if (strcmp(code, lastHubTargetCode) != 0)
    {
        ShapeData target;
        if (!shapeParseCode(code, &target))
            return;

        for (int i = 0; i < 32 * 32; i++)
            hubTargetGfx[i] = 0;

        /* 32x32 display: four 16x16 quadrants and nested layers. */
        for (int layer = 0; layer < target.layer_count; layer++)
        {
            for (int y = 0; y < 32; y++)
                for (int x = 0; x < 32; x++)
                {
                    int quadrant = (y / 16) * 2 + (x / 16);
                    int localX = (x & 15) / 2;
                    int localY = (y & 15) / 2;
                    const ShapePart *part =
                        &target.layer[layer].part[quadrant];

                    if (part->shape != SHAPE_NONE &&
                        shapePixelInside(
                            part->shape, localX, localY, layer))
                    {
                        hubTargetGfx[y * 32 + x] =
                            getOpaqueItemColor(part->color);
                    }
                }
        }

        strncpy(lastHubTargetCode, code, sizeof(lastHubTargetCode) - 1);
        lastHubTargetCode[sizeof(lastHubTargetCode) - 1] = '\0';
    }

    oamSet(
        &oamMain,
        0,
        216,
        0,
        0,
        15,
        SpriteSize_32x32,
        SpriteColorFormat_Bmp,
        hubTargetGfx,
        -1,
        false,
        false,
        false,
        false,
        false
    );
}

void renderFactory(const GameState *game)
{
    if (game == NULL || factoryPixels == NULL)
        return;

    oamClear(
        &oamSub,
        FIRST_MACHINE_SPRITE,
        SPRITE_COUNT - FIRST_MACHINE_SPRITE
    );

    updateWorldBackground(game);
    drawHubTarget(game);

    /* Keep the Hub sprite anchored to its world tile as the camera moves. */
    if (hubGfx != NULL)
    {
        int hubScreenX =
            128 + (HUB_WORLD_X - game->world.camera.x) * 16;
        int hubScreenY =
            96 + (HUB_WORLD_Y - game->world.camera.y) * 16;

        int hideHub =
            hubScreenX >= SCREEN_WIDTH ||
            hubScreenY >= SCREEN_HEIGHT ||
            hubScreenX + 64 <= 0 ||
            hubScreenY + 64 <= 0;

        oamSet(
            &oamSub,
            0,
            hubScreenX,
            hubScreenY,
            0,
            2,
            SpriteSize_64x64,
            SpriteColorFormat_Bmp,
            hubGfx,
            -1,
            false,
            hideHub,
            false,
            false,
            false
        );
    }

    int spriteId = FIRST_MACHINE_SPRITE;

    /* Draw conveyor belts; reserve OAM capacity for machines and items. */
    int beltSpriteCount = 0;
    for (int i = 0; i < MAX_BELT_SEGMENTS; i++)
    {
        const BeltSegment *belt =
            &game->belts.segments[i];

        if (!belt->active)
            continue;

        int rotation = belt->direction & 3;
        u16 *gfx = beltAnimatedGfx[rotation];

        /*
         * Find the segment that actually turns into this tile.
         * Do not stop at the first predecessor: a connected junction can
         * have a straight feeder before its turning feeder in the pool.
         */
        static const int directionX[4] = {0, 1, 0, -1};
        static const int directionY[4] = {-1, 0, 1, 0};
        int hasStraightInput = 0;
        int hasRightSideInput = 0;
        int hasLeftSideInput = 0;

        for (int previousIndex = 0;
             previousIndex < MAX_BELT_SEGMENTS;
             previousIndex++)
        {
            const BeltSegment *previous =
                &game->belts.segments[previousIndex];

            if (!previous->active || previous == belt)
                continue;

            int previousDirection = previous->direction & 3;
            if (previous->x + directionX[previousDirection] != belt->x ||
                previous->y + directionY[previousDirection] != belt->y)
                continue;

            /*
             * Match the original Shapez direction choice:
             * a straight incoming belt takes priority over side inputs;
             * a corner is selected only when exactly one side feeds in.
             */
            if (previousDirection == rotation)
                hasStraightInput = 1;
            else if (previousDirection == ((rotation + 1) & 3))
                hasRightSideInput = 1;
            else if (previousDirection == ((rotation + 3) & 3))
                hasLeftSideInput = 1;
        }

        if (!hasStraightInput)
        {
            /*
             * Original Shapez corner sprites are oriented from the
             * incoming direction, not from the destination belt alone.
             */
            int incomingDirection = -1;
            if (hasRightSideInput && !hasLeftSideInput)
                incomingDirection = (rotation + 3) & 3;
            else if (hasLeftSideInput && !hasRightSideInput)
                incomingDirection = (rotation + 1) & 3;

            if (incomingDirection >= 0)
            {
                int turn = (rotation - incomingDirection + 4) & 3;
                if (turn == 1 && beltRightGfx[incomingDirection] != NULL)
                    gfx = beltRightGfx[incomingDirection];
                else if (turn == 3 && beltLeftGfx[incomingDirection] != NULL)
                    gfx = beltLeftGfx[incomingDirection];
            }
        }

        if (gfx == NULL)
            continue;

        int screenX =
            128 + (belt->x - game->world.camera.x) * 16;

        int screenY =
            96 + (belt->y - game->world.camera.y) * 16;

        if (screenX >= SCREEN_WIDTH ||
            screenY >= SCREEN_HEIGHT ||
            screenX + 16 <= 0 ||
            screenY + 16 <= 0)
            continue;

        if (spriteId >= PREVIEW_SPRITE ||
            beltSpriteCount >= MAX_RENDERED_BELTS)
            break;

        oamSet(
            &oamSub,
            spriteId,
            screenX,
            screenY,
            2,
            15,
            SpriteSize_16x16,
            SpriteColorFormat_Bmp,
            gfx,
            -1,
            false,
            false,
            false,
            false,
            false
        );

        spriteId++;
        beltSpriteCount++;
    }

    /* Draw factory machines. */
    int machineSpriteCount = 0;
    for (int i = 0; i < game->factory.building_count; i++)
    {
        const Building *building =
            &game->factory.buildings[i];

        int screenX =
            128 + (building->x - game->world.camera.x) * 16;
        int screenY =
            96 + (building->y - game->world.camera.y) * 16;

        if (building->type == BUILDING_TUNNEL)
        {
            int rotation = building->rotation & 3;
            u16 *gfx = tunnelGfx[rotation];

            if (gfx == NULL || screenX >= SCREEN_WIDTH ||
                screenY >= SCREEN_HEIGHT || screenX + 16 <= 0 ||
                screenY + 16 <= 0 || spriteId >= PREVIEW_SPRITE ||
                machineSpriteCount >= MAX_RENDERED_MACHINES)
                continue;

            oamSet(&oamSub, spriteId, screenX, screenY, 1, 15,
                SpriteSize_16x16, SpriteColorFormat_Bmp,
                gfx, -1, false, false, false, false, false);
            spriteId++;
            machineSpriteCount++;
            continue;
        }

        if (building->type == BUILDING_TRASH)
        {
            if (trashGfx == NULL || screenX >= SCREEN_WIDTH ||
                screenY >= SCREEN_HEIGHT || screenX + 16 <= 0 ||
                screenY + 16 <= 0 || spriteId >= PREVIEW_SPRITE ||
                machineSpriteCount >= MAX_RENDERED_MACHINES)
                continue;

            oamSet(&oamSub, spriteId, screenX, screenY, 1, 15,
                SpriteSize_16x16, SpriteColorFormat_Bmp,
                trashGfx, -1, false, false, false, false, false);
            spriteId++;
            machineSpriteCount++;
            continue;
        }

        if (building->type < BUILDING_EXTRACTOR ||
            building->type > BUILDING_BALANCER)
            continue;

        int machineIndex =
            building->type - BUILDING_EXTRACTOR;

        int rotation = building->rotation & 3;

        u16 *gfx =
            machineGfx[machineIndex][rotation];

        if (gfx == NULL)
            continue;

        int width =
            (rotation & 1)
            ? machineImages[machineIndex].height
            : machineImages[machineIndex].width;

        int height =
            (rotation & 1)
            ? machineImages[machineIndex].width
            : machineImages[machineIndex].height;

        if (screenX >= SCREEN_WIDTH ||
            screenY >= SCREEN_HEIGHT ||
            screenX + width <= 0 ||
            screenY + height <= 0)
            continue;

        if (spriteId >= PREVIEW_SPRITE ||
            machineSpriteCount >= MAX_RENDERED_MACHINES)
            break;

        SpriteSize size =
            oamDimensionsToSize(width, height);

        oamSet(
            &oamSub,
            spriteId,
            screenX,
            screenY,
            1,
            15,
            size,
            SpriteColorFormat_Bmp,
            gfx,
            -1,
            false,
            false,
            false,
            false,
            false
        );

        spriteId++;
        machineSpriteCount++;
    }

    /* Draw moving items above belts and machines. */
    int itemSpriteCount = 0;
    for (int i = 0; i < MAX_BELT_SEGMENTS; i++)
    {
        const BeltSegment *belt =
            &game->belts.segments[i];

        if (!belt->active || belt->item_id == 0)
            continue;

        if (spriteId >= PREVIEW_SPRITE ||
            itemSpriteCount >= ITEM_RENDER_CAPACITY)
            break;

        const Item *item =
            findRenderItem(&game->items, belt->item_id);

        if (item == NULL)
            continue;

        int screenX =
            128 + (belt->x - game->world.camera.x) * 16;

        int screenY =
            96 + (belt->y - game->world.camera.y) * 16;

        int movement =
            (belt->progress * 16) / BELT_PROGRESS_MAX;

        switch (belt->direction)
        {
            case BELT_UP:
                screenY -= movement;
                break;

            case BELT_RIGHT:
                screenX += movement;
                break;

            case BELT_DOWN:
                screenY += movement;
                break;

            case BELT_LEFT:
                screenX -= movement;
                break;
        }

        screenX += 3;
        screenY += 3;

        if (screenX >= SCREEN_WIDTH ||
            screenY >= SCREEN_HEIGHT ||
            screenX + 16 <= 0 ||
            screenY + 16 <= 0)
            continue;

        u16 *gfx = itemGfx[itemSpriteCount];
        if (gfx == NULL)
            continue;

        renderItemPixels(item, gfx);

        oamSet(
            &oamSub,
            spriteId,
            screenX,
            screenY,
            0,
            15,
            SpriteSize_16x16,
            SpriteColorFormat_Bmp,
            gfx,
            -1,
            false,
            false,
            false,
            false,
            false
        );

        spriteId++;
        itemSpriteCount++;
    }

    /* Draw selected machine preview. */
    if (game->build.active &&
        game->build.preview_valid &&
        game->build.selected_type >= BUILDING_EXTRACTOR &&
        game->build.selected_type <= BUILDING_BALANCER)
    {
        int machineIndex =
            game->build.selected_type - BUILDING_EXTRACTOR;

        int rotation = game->build.rotation & 3;

        u16 *gfx =
            previewGfx[machineIndex][rotation];

        if (gfx != NULL)
        {
            int width =
                (rotation & 1)
                ? machineImages[machineIndex].height
                : machineImages[machineIndex].width;

            int height =
                (rotation & 1)
                ? machineImages[machineIndex].width
                : machineImages[machineIndex].height;

            int screenX =
                128 +
                (game->build.preview_position.x -
                 game->world.camera.x) * 16;

            int screenY =
                96 +
                (game->build.preview_position.y -
                 game->world.camera.y) * 16;

            if (screenX < SCREEN_WIDTH &&
                screenY < SCREEN_HEIGHT &&
                screenX + width > 0 &&
                screenY + height > 0)
            {
                SpriteSize size =
                    oamDimensionsToSize(width, height);

                oamSet(
                    &oamSub,
                    PREVIEW_SPRITE,
                    screenX,
                    screenY,
                    0,
                    15,
                    size,
                    SpriteColorFormat_Bmp,
                    gfx,
                    -1,
                    false,
                    false,
                    false,
                    false,
                    false
                );
            }
        }
    }

    /* Underground tunnel placement preview. */
    if (game->build.active && game->build.preview_valid &&
        game->build.selected_type == BUILDING_TUNNEL)
    {
        int rotation = game->build.rotation & 3;
        u16 *gfx = tunnelPreviewGfx[rotation];
        int screenX = 128 +
            (game->build.preview_position.x - game->world.camera.x) * 16;
        int screenY = 96 +
            (game->build.preview_position.y - game->world.camera.y) * 16;

        if (gfx != NULL && screenX < SCREEN_WIDTH &&
            screenY < SCREEN_HEIGHT && screenX + 16 > 0 &&
            screenY + 16 > 0)
        {
            oamSet(&oamSub, PREVIEW_SPRITE, screenX, screenY, 0, 15,
                SpriteSize_16x16, SpriteColorFormat_Bmp,
                gfx, -1, false, false, false, false, false);
        }
    }

    /* Trash-station placement preview. */
    if (game->build.active && game->build.preview_valid &&
        game->build.selected_type == BUILDING_TRASH &&
        trashPreviewGfx != NULL)
    {
        int screenX = 128 +
            (game->build.preview_position.x - game->world.camera.x) * 16;
        int screenY = 96 +
            (game->build.preview_position.y - game->world.camera.y) * 16;

        if (screenX < SCREEN_WIDTH && screenY < SCREEN_HEIGHT &&
            screenX + 16 > 0 && screenY + 16 > 0)
        {
            oamSet(&oamSub, PREVIEW_SPRITE, screenX, screenY, 0, 15,
                SpriteSize_16x16, SpriteColorFormat_Bmp,
                trashPreviewGfx, -1, false, false, false, false, false);
        }
    }

    /* Draw a translucent machine ghost while dragging it. */
    if (game->move.active && game->move.preview_valid &&
        game->move.building_index >= 0 &&
        game->move.building_index < game->factory.building_count)
    {
        const Building *building =
            &game->factory.buildings[game->move.building_index];

        if (building->type >= BUILDING_EXTRACTOR &&
            building->type <= BUILDING_BALANCER)
        {
            int machineIndex =
                building->type - BUILDING_EXTRACTOR;
            int rotation = building->rotation & 3;
            int width = (rotation & 1)
                ? machineImages[machineIndex].height
                : machineImages[machineIndex].width;
            int height = (rotation & 1)
                ? machineImages[machineIndex].width
                : machineImages[machineIndex].height;

            int screenX =
                128 + (game->move.target_x - game->world.camera.x) * 16;
            int screenY =
                96 + (game->move.target_y - game->world.camera.y) * 16;

            if (screenX < SCREEN_WIDTH &&
                screenY < SCREEN_HEIGHT &&
                screenX + width > 0 &&
                screenY + height > 0)
            {
                SpriteSize size = oamDimensionsToSize(width, height);
                u16 *gfx = previewGfx[machineIndex][rotation];

                if (gfx != NULL && size != SpriteSize_Invalid)
                {
                    oamSet(
                        &oamSub,
                        PREVIEW_SPRITE,
                        screenX,
                        screenY,
                        0,
                        15,
                        size,
                        SpriteColorFormat_Bmp,
                        gfx,
                        -1,
                        false,
                        false,
                        false,
                        false,
                        false
                    );
                }
            }
        }
    }
}

void renderControls(const GameState *game)
{
    (void)game;
}

void renderUpdate(void)
{
    updateBeltAnimation();
    bgUpdate();
    oamUpdate(&oamMain);
    oamUpdate(&oamSub);
}
