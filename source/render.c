
#include <nds.h>
#include <string.h>

#include "render.h"
#include "hub_sprite.h"
#include "machine_sprites.h"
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
static u16 *factoryMap;

static u16 *machineGfx[MACHINE_COUNT][4];
static u16 *previewGfx[MACHINE_COUNT][4];
static u16 *itemGfx[ITEM_RENDER_CAPACITY];
static u16 *beltCornerGfx[4][4];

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
    { beltPixels, BELT_WIDTH, BELT_HEIGHT },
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

static int beltPixelInArm(int x, int y, int direction)
{
    int dx = x - 7;
    int dy = y - 7;
    int ax = dx < 0 ? -dx : dx;
    int ay = dy < 0 ? -dy : dy;

    switch (direction & 3)
    {
        case BELT_UP:    return dy <= 0 && ax <= 3;
        case BELT_RIGHT: return dx >= 0 && ay <= 3;
        case BELT_DOWN:  return dy >= 0 && ax <= 3;
        default:         return dx <= 0 && ay <= 3;
    }
}

/* Prebuild all turn combinations so conveyor bends are drawn as real Ls. */
static void prepareBeltCornerSprites(void)
{
    for (int incoming = 0; incoming < 4; incoming++)
        for (int outgoing = 0; outgoing < 4; outgoing++)
        {
            if (incoming == outgoing)
                continue;

            u16 *pixels = oamAllocateGfx(
                &oamSub, SpriteSize_16x16, SpriteColorFormat_Bmp);
            beltCornerGfx[incoming][outgoing] = pixels;
            if (pixels == NULL)
                continue;

            int entry = (incoming + 2) & 3;
            for (int y = 0; y < 16; y++)
                for (int x = 0; x < 16; x++)
                {
                    int inArm = beltPixelInArm(x, y, entry);
                    int outArm = beltPixelInArm(x, y, outgoing);
                    u16 color = 0;

                    if (inArm || outArm)
                    {
                        int edge = (inArm && (x == 4 || x == 11 ||
                                              y == 4 || y == 11)) ||
                                   (outArm && (x == 4 || x == 11 ||
                                               y == 4 || y == 11));
                        color = 0x8000 | (edge
                            ? RGB15(5, 7, 9)
                            : RGB15(22, 24, 25));

                        /* Small moving-direction chevrons on the belt. */
                        if ((outgoing == BELT_RIGHT && x >= 9 && x <= 12 &&
                             (y == 5 || y == 7 || y == 9)) ||
                            (outgoing == BELT_LEFT && x >= 3 && x <= 6 &&
                             (y == 5 || y == 7 || y == 9)) ||
                            (outgoing == BELT_DOWN && y >= 9 && y <= 12 &&
                             (x == 5 || x == 7 || x == 9)) ||
                            (outgoing == BELT_UP && y >= 3 && y <= 6 &&
                             (x == 5 || x == 7 || x == 9)))
                            color = 0x8000 | RGB15(31, 31, 31);
                    }
                    pixels[y * 16 + x] = color;
                }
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

static u16 getOpaqueItemColor(int color)
{
    if (color < 0 || color >= ITEM_COLOR_COUNT)
        color = COLOR_WHITE;
    return (u16)(0x8000 | itemColors[color]);
}

/* Draw the actual four-quadrant shape and its visible stacked layers. */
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
        for (int y = 2; y <= 13; y++)
            for (int x = 2; x <= 13; x++)
            {
                int dx = x - 7;
                int dy = y - 7;
                if (dx * dx + dy * dy <= 34)
                    pixels[y * 16 + x] = color;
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
                int localX = x & 7;
                int localY = y & 7;
                const ShapePart *part =
                    &item->data.shape.layer[layer].part[quadrant];

                if (part->shape == SHAPE_NONE)
                    continue;

                if (shapePixelInside(
                    part->shape, localX, localY, layer))
                {
                    pixels[y * 16 + x] =
                        getOpaqueItemColor(part->color);
                }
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
static void updateWorldBackground(const GameState *game)
{
    if (game == NULL || factoryMap == NULL) return;

    if (cachedCameraX == game->world.camera.x &&
        cachedCameraY == game->world.camera.y &&
        cachedWorldSeed == game->world.seed)
        return;

    for (int y = 0; y < MAP_HEIGHT; y++)
        for (int x = 0; x < MAP_WIDTH; x++)
        {
            /* Two 8x8 BG tiles make one 16x16 world cell. */
            int worldX = game->world.camera.x - 8 + x / 2;
            int worldY = game->world.camera.y - 6 + y / 2;
            int tile = TILE_FLOOR;

            if (worldIsInside(worldX, worldY))
            {
                WorldTileType type =
                    worldGetTileType(&game->world, worldX, worldY);

                if (type == WORLD_TILE_SHAPE_SOURCE)
                {
                    unsigned char resourceIndex = 0;
                    worldGetResourceAt(
                        &game->world, worldX, worldY, &resourceIndex);
                    int shapeVariant = resourceIndex == 11
                        ? 0
                        : (resourceIndex % 12) % TILE_SHAPE_VARIANT_COUNT;
                    tile = TILE_SHAPE_SOURCE +
                           shapeVariant * TILE_SUBTILE_COUNT;
                }
                else if (type == WORLD_TILE_COLOR_SOURCE)
                {
                    ShapeColor resourceColor = COLOR_RED;
                    if (worldGetColorAt(
                        &game->world, worldX, worldY, &resourceColor))
                    {
                        int colorIndex =
                            (int)resourceColor - (int)COLOR_RED;
                        if (colorIndex < 0) colorIndex = 0;
                        if (colorIndex >= RESOURCE_COLOR_COUNT)
                            colorIndex = RESOURCE_COLOR_COUNT - 1;
                        tile = TILE_COLOR_SOURCE +
                               colorIndex * TILE_SUBTILE_COUNT;
                    }
                }
                else
                {
                    unsigned char variant =
                        worldGetTileVariant(&game->world, worldX, worldY);
                    switch (variant)
                    {
                        case 0: tile = TILE_FLOOR; break;
                        case 1: tile = TILE_GRID; break;
                        case 2: tile = TILE_CORNER; break;
                        default: tile = TILE_PLAIN; break;
                    }
                }
            }

            int quadrant = (x & 1) | ((y & 1) << 1);
            factoryMap[y * MAP_WIDTH + x] = (u16)(tile + quadrant);
        }

    cachedCameraX = game->world.camera.x;
    cachedCameraY = game->world.camera.y;
    cachedWorldSeed = game->world.seed;
}

void renderInit(void)
{
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);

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
        BgType_Text8bpp,
        BgSize_T_256x256,
        0,
        1
    );

    bgSetPriority(factoryBg, 3);

    u8 *tiles = (u8 *)BG_TILE_RAM_SUB(1);
    factoryMap = (u16 *)BG_MAP_RAM_SUB(0);

    memset(tiles, 0, 64 * TILE_BYTES);
    memset(factoryMap, 0, 2048);

    for (int quadrant = 0; quadrant < TILE_SUBTILE_COUNT; quadrant++)
    {
        createTerrainTile(tiles, TILE_FLOOR + quadrant, quadrant, 0);
        createTerrainTile(tiles, TILE_GRID + quadrant, quadrant, 1);
        createTerrainTile(tiles, TILE_CORNER + quadrant, quadrant, 2);
        createTerrainTile(tiles, TILE_PLAIN + quadrant, quadrant, 3);

        for (int shapeVariant = 0;
             shapeVariant < TILE_SHAPE_VARIANT_COUNT;
             shapeVariant++)
        {
            createShapeResourceTile(
                tiles,
                TILE_SHAPE_SOURCE +
                    shapeVariant * TILE_SUBTILE_COUNT + quadrant,
                quadrant,
                shapeVariant + 1);
        }
    }

    /* Give each color deposit its own tile set and palette entry. */
    static const u16 resourcePalette[RESOURCE_COLOR_COUNT] = {
        RGB15(31, 2, 2),    /* red */
        RGB15(2, 31, 5),    /* green */
        RGB15(3, 4, 31),    /* blue */
        RGB15(31, 28, 1),   /* yellow */
        RGB15(24, 3, 31),   /* purple */
        RGB15(2, 27, 31),   /* cyan */
        RGB15(31, 31, 31)   /* white */
    };

    for (int color = 0; color < RESOURCE_COLOR_COUNT; color++)
    {
        int paletteIndex = 8 + color;
        for (int quadrant = 0; quadrant < TILE_SUBTILE_COUNT; quadrant++)
        {
            createResourceTile(
                tiles,
                TILE_COLOR_SOURCE +
                    color * TILE_SUBTILE_COUNT + quadrant,
                paletteIndex,
                quadrant);
        }
        BG_PALETTE_SUB[paletteIndex] = resourcePalette[color];
    }

    BG_PALETTE_SUB[0] = RGB15(1, 2, 4);
    BG_PALETTE_SUB[1] = RGB15(13, 15, 18);     /* neutral slate */
    BG_PALETTE_SUB[2] = RGB15(20, 22, 26);    /* grid edges */
    BG_PALETTE_SUB[3] = RGB15(31, 23, 3);     /* shape deposit gold */
    BG_PALETTE_SUB[5] = RGB15(13, 19, 13);    /* visible green ground */
    BG_PALETTE_SUB[6] = RGB15(22, 16, 9);    /* warm earth */
    BG_PALETTE_SUB[7] = RGB15(17, 18, 18);   /* neutral dark stone */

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
            &oamSub,
            0,
            96,
            64,
            0,
            2,
            SpriteSize_64x64,
            SpriteColorFormat_Bmp,
            hubGfx,
            -1,
            false,
            false,
            false,
            false,
            false
        );
    }

    prepareMachineSprites();
    prepareItemSprites();
    prepareBeltCornerSprites();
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
    if (game == NULL || factoryMap == NULL)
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
        u16 *gfx = machineGfx[1][rotation];

        /* If another belt feeds this tile from a different direction,
           use an L-shaped conveyor sprite instead of a straight segment. */
        for (int previousIndex = 0;
             previousIndex < MAX_BELT_SEGMENTS;
             previousIndex++)
        {
            const BeltSegment *previous =
                &game->belts.segments[previousIndex];
            if (!previous->active || previous == belt)
                continue;

            int previousDirection = previous->direction & 3;
            static const int directionX[4] = {0, 1, 0, -1};
            static const int directionY[4] = {-1, 0, 1, 0};
            if (previous->x + directionX[previousDirection] == belt->x &&
                previous->y + directionY[previousDirection] == belt->y)
            {
                if (previousDirection != rotation &&
                    beltCornerGfx[previousDirection][rotation] != NULL)
                    gfx = beltCornerGfx[previousDirection][rotation];
                break;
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
    bgUpdate();
    oamUpdate(&oamMain);
    oamUpdate(&oamSub);
}
