#include <nds.h>
#include <string.h>

#include "render.h"
#include "hub_sprite.h"

#define TILE_BYTES 64
#define MAP_WIDTH 32
#define MAP_HEIGHT 32

#define TILE_FLOOR 1
#define TILE_GRID 2
#define TILE_CORNER 3
#define TILE_PLAIN 4

static int factoryBg;
static u16 *hubGfx;
static u16 *factoryMap;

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

static void createMachineTile(
    u8 *tiles,
    int tileNumber,
    int color
)
{
    u8 *tile = tiles + tileNumber * TILE_BYTES;

    for (int y = 0; y < 8; y++)
    {
        for (int x = 0; x < 8; x++)
        {
            if (x == 0 || x == 7 || y == 0 || y == 7)
                tile[y * 8 + x] = 2;
            else
                tile[y * 8 + x] = color;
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

    BG_PALETTE_SUB[3] = RGB15(0, 24, 12);
    BG_PALETTE_SUB[4] = RGB15(5, 20, 31);
    BG_PALETTE_SUB[5] = RGB15(31, 18, 2);
    BG_PALETTE_SUB[6] = RGB15(25, 8, 25);
    BG_PALETTE_SUB[7] = RGB15(31, 8, 8);
    BG_PALETTE_SUB[8] = RGB15(5, 27, 25);
    BG_PALETTE_SUB[9] = RGB15(25, 25, 5);
    BG_PALETTE_SUB[10] = RGB15(18, 18, 24);

    for (int i = 1; i <= 8; i++)
    {
        createMachineTile(
            tiles,
            4 + i,
            2 + i
        );
    }

    oamInit(&oamSub, SpriteMapping_Bmp_1D_128, false);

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

    bgShow(factoryBg);
}

void renderFactory(const GameState *game)
{
    if (game == NULL || factoryMap == NULL)
        return;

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

    for (int i = 0; i < game->factory.building_count; i++)
    {
        const Building *building =
            &game->factory.buildings[i];

        if (building->type < BUILDING_EXTRACTOR ||
            building->type > BUILDING_BALANCER)
            continue;

        int width;
        int height;

        factoryGetBuildingSize(
            (BuildingType)building->type,
            building->rotation,
            &width,
            &height
        );

        int startX =
            16 + (building->x - game->world.camera.x) * 2;

        int startY =
            12 + (building->y - game->world.camera.y) * 2;

        int tile = 4 + building->type;

        for (int y = 0; y < height * 2; y++)
        {
            for (int x = 0; x < width * 2; x++)
            {
                int screenX = startX + x;
                int screenY = startY + y;

                if (screenX < 0 || screenX >= MAP_WIDTH ||
                    screenY < 0 || screenY >= MAP_HEIGHT)
                    continue;

                factoryMap[
                    screenY * MAP_WIDTH + screenX
                ] = tile;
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