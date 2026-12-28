
#include <nds.h>
#include <string.h>

#include "render.h"
#include "factory.h"
#include "world.h"

#define SCREEN_W 256
#define SCREEN_H 192

#define GRID_SIZE 16

#define COLOR_BG       RGB15(3, 4, 7)
#define COLOR_GRID     RGB15(8, 10, 14)
#define COLOR_EXTRACT  RGB15(5, 20, 8)
#define COLOR_BELT     RGB15(18, 18, 20)
#define COLOR_CUTTER   RGB15(25, 7, 7)
#define COLOR_ROTATER  RGB15(7, 12, 25)
#define COLOR_PAINTER  RGB15(22, 12, 3)
#define COLOR_MIXER    RGB15(15, 5, 22)
#define COLOR_STACKER  RGB15(20, 17, 5)
#define COLOR_BALANCER RGB15(5, 20, 20)
#define COLOR_TRASH    RGB15(20, 5, 15)

static int bottomBg;
static int topBg;

static u16 *bottomPixels;
static u16 *topPixels;

static void putPixel(
    u16 *pixels,
    int x,
    int y,
    u16 color
)
{
    if (pixels == 0)
        return;

    if (x < 0 || x >= 256 ||
        y < 0 || y >= 256)
        return;

    pixels[y * 256 + x] = color | BIT(15);
}

static void fillRect(
    u16 *pixels,
    int x,
    int y,
    int width,
    int height,
    u16 color
)
{
    for (int py = 0; py < height; py++)
    {
        for (int px = 0; px < width; px++)
        {
            putPixel(
                pixels,
                x + px,
                y + py,
                color
            );
        }
    }
}

static u16 getBuildingColor(BuildingType type)
{
    switch (type)
    {
        case BUILDING_EXTRACTOR:
            return COLOR_EXTRACT;

        case BUILDING_BELT:
            return COLOR_BELT;

        case BUILDING_CUTTER:
            return COLOR_CUTTER;

        case BUILDING_ROTATER:
            return COLOR_ROTATER;

        case BUILDING_PAINTER:
            return COLOR_PAINTER;

        case BUILDING_MIXER:
            return COLOR_MIXER;

        case BUILDING_STACKER:
            return COLOR_STACKER;

        case BUILDING_BALANCER:
            return COLOR_BALANCER;

        case BUILDING_TRASH:
            return COLOR_TRASH;

        default:
            return RGB15(10, 10, 10);
    }
}

static void drawGrid(const GameState *game)
{
    int zoom = game->world.zoom;

    if (zoom < 1)
        zoom = 1;

    if (zoom > 3)
        zoom = 3;

    int cellPixels = GRID_SIZE * zoom;

    int centerX = game->world.camera.x;
    int centerY = game->world.camera.y;

    int startX = 128 -
        (centerX * cellPixels) % cellPixels;

    int startY = 96 -
        (centerY * cellPixels) % cellPixels;

    for (int x = startX; x < SCREEN_W; x += cellPixels)
    {
        fillRect(
            bottomPixels,
            x, 0, 1, SCREEN_H,
            COLOR_GRID
        );
    }

    for (int y = startY; y < SCREEN_H; y += cellPixels)
    {
        fillRect(
            bottomPixels,
            0, y, SCREEN_W, 1,
            COLOR_GRID
        );
    }
}

static void drawBuildings(const GameState *game)
{
    int zoom = game->world.zoom;

    if (zoom < 1)
        zoom = 1;

    if (zoom > 3)
        zoom = 3;

    int cellPixels = GRID_SIZE * zoom;

    for (int i = 0;
         i < game->factory.building_count;
         i++)
    {
        const Building *building =
            &game->factory.buildings[i];

        if (!building->active)
            continue;

        int width;
        int height;

        factoryGetBuildingSize(
            (BuildingType)building->type,
            building->rotation,
            &width,
            &height
        );

        int screenX =
            128 + (building->x -
            game->world.camera.x) * cellPixels;

        int screenY =
            96 + (building->y -
            game->world.camera.y) * cellPixels;

        int pixelWidth = width * cellPixels;
        int pixelHeight = height * cellPixels;

        if (screenX >= SCREEN_W ||
            screenY >= SCREEN_H ||
            screenX + pixelWidth <= 0 ||
            screenY + pixelHeight <= 0)
            continue;

        fillRect(
            bottomPixels,
            screenX + 1,
            screenY + 1,
            pixelWidth - 2,
            pixelHeight - 2,
            getBuildingColor(
                (BuildingType)building->type
            )
        );

        /* Building center marker. */
        fillRect(
            bottomPixels,
            screenX + pixelWidth / 2 - 1,
            screenY + pixelHeight / 2 - 1,
            3, 3,
            RGB15(25, 25, 25)
        );
    }
}

void renderInit(void)
{
    videoSetMode(MODE_5_2D);
    videoSetModeSub(MODE_5_2D);

    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);

    bottomBg = bgInit(
        2,
        BgType_Bmp16,
        BgSize_B16_256x256,
        0,
        0
    );

    topBg = bgInitSub(
        2,
        BgType_Bmp16,
        BgSize_B16_256x256,
        0,
        0
    );

    bottomPixels = bgGetGfxPtr(bottomBg);
    topPixels = bgGetGfxPtr(topBg);

    memset(
        bottomPixels,
        0,
        256 * 256 * sizeof(u16)
    );

    memset(
        topPixels,
        0,
        256 * 256 * sizeof(u16)
    );

    bgShow(bottomBg);
    bgShow(topBg);
}

void renderFactory(const GameState *game)
{
    if (game == 0 || bottomPixels == 0)
        return;

    fillRect(
        bottomPixels,
        0, 0, 256, 192,
        COLOR_BG
    );

    drawGrid(game);
    drawBuildings(game);
}

void renderControls(const GameState *game)
{
    if (topPixels == 0)
        return;

    fillRect(
        topPixels,
        0, 0, 256, 192,
        RGB15(3, 5, 9)
    );

    /* Header panel */
    fillRect(
        topPixels,
        8, 8, 240, 28,
        RGB15(8, 12, 20)
    );

    /* Tool selection panels */
    for (int i = 0; i < 10; i++)
    {
        int x = 8 + (i % 5) * 48;
        int y = 48 + (i / 5) * 48;

        fillRect(
            topPixels,
            x, y, 40, 40,
            RGB15(12, 16, 23)
        );
    }

    /* Factory information panel */
    fillRect(
        topPixels,
        8, 150, 240, 32,
        RGB15(8, 12, 20)
    );

    (void)game;
}

void renderUpdate(void)
{
    swiWaitForVBlank();
}
