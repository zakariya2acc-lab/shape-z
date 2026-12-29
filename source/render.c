
#include <nds.h>
#include <string.h>

#include "render.h"
#include "hub_sprite.h"
#include "machine_sprites.h"

#define TILE_BYTES 64
#define MAP_WIDTH 32
#define MAP_HEIGHT 32

#define TILE_FLOOR 1
#define TILE_GRID 2
#define TILE_CORNER 3
#define TILE_PLAIN 4

#define MACHINE_COUNT 8
#define FIRST_MACHINE_SPRITE 1
#define PREVIEW_SPRITE (SPRITE_COUNT - 1)

static int factoryBg;
static u16 *hubGfx;
static u16 *factoryMap;

static u16 *machineGfx[MACHINE_COUNT][4];
static u16 *previewGfx[MACHINE_COUNT][4];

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

static void createTile(
    u8 *tiles,
    int tileNumber,
    int verticalLine,
    int horizontalLine
)
{
    u8 *tile = tiles + tileNumber * TILE_BYTES;

    for (int y = 0; y < 8; y++)
    {
        for (int x = 0; x < 8; x++)
        {
            int color = 1;

            if (verticalLine && x == 7)
                color = 2;

            if (horizontalLine && y == 7)
                color = 2;

            tile[y * 8 + x] = color;
        }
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

        red = red / 2;
        green = green / 2;
        blue = blue / 2;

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

void renderInit(void)
{
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);

    vramSetBankC(VRAM_C_SUB_BG);
    vramSetBankD(VRAM_D_SUB_SPRITE);

    factoryBg = bgInitSub(
        2,
        BgType_Text8bpp,
        BgSize_T_256x256,
        0,
        1
    );

    u8 *tiles = (u8 *)BG_TILE_RAM_SUB(1);
    factoryMap = (u16 *)BG_MAP_RAM_SUB(0);

    memset(tiles, 0, 64 * TILE_BYTES);
    memset(factoryMap, 0, 2048);

    createTile(tiles, TILE_FLOOR, 0, 0);
    createTile(tiles, TILE_GRID, 1, 1);
    createTile(tiles, TILE_CORNER, 1, 0);
    createTile(tiles, TILE_PLAIN, 0, 1);

    BG_PALETTE_SUB[0] = RGB15(3, 4, 7);
    BG_PALETTE_SUB[1] = RGB15(5, 7, 10);
    BG_PALETTE_SUB[2] = RGB15(10, 13, 18);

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
            15,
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

    bgShow(factoryBg);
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

    for (int y = 0; y < MAP_HEIGHT; y++)
    {
        for (int x = 0; x < MAP_WIDTH; x++)
        {
            int vertical = (x % 2 == 1);
            int horizontal = (y % 2 == 1);

            int tile;

            if (vertical && horizontal)
                tile = TILE_GRID;
            else if (vertical)
                tile = TILE_CORNER;
            else if (horizontal)
                tile = TILE_PLAIN;
            else
                tile = TILE_FLOOR;

            factoryMap[y * MAP_WIDTH + x] = tile;
        }
    }

    int spriteId = FIRST_MACHINE_SPRITE;

    /* Draw conveyor belts behind machines. */
    for (int i = 0; i < MAX_BELT_SEGMENTS; i++)
    {
        const BeltSegment *belt =
            &game->belts.segments[i];

        if (!belt->active)
            continue;

        int rotation = belt->direction & 3;

        u16 *gfx = machineGfx[1][rotation];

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

        if (spriteId >= PREVIEW_SPRITE)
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
    }

    /* Draw factory machines. */
    for (int i = 0; i < game->factory.building_count; i++)
    {
        const Building *building =
            &game->factory.buildings[i];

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

        int screenX =
            128 + (building->x - game->world.camera.x) * 16;

        int screenY =
            96 + (building->y - game->world.camera.y) * 16;

        if (screenX >= SCREEN_WIDTH ||
            screenY >= SCREEN_HEIGHT ||
            screenX + width <= 0 ||
            screenY + height <= 0)
            continue;

        if (spriteId >= PREVIEW_SPRITE)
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
}

void renderControls(const GameState *game)
{
    (void)game;
}

void renderUpdate(void)
{
    bgUpdate();
    oamUpdate(&oamSub);
}
