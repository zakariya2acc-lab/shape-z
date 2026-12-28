
#include <nds.h>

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
static u16 *bottomPixels;

static void putPixel(int x, int y, u16 color)
{
    if (bottomPixels == 0)
        return;

    if (x < 0 || x >= 256 ||
        y < 0 || y >= 256)
        return;

    bottomPixels[y * 256 + x] = color | BIT(15);
}

static void fillRect(
    int x,
    int y,
    int width,
    int height,
    u16 color
)
{
    for (int py = 0; py < height; py++)
        for (int px = 0; px < width; px++)
            putPixel(x + px, y + py, color);
}

static u16 getBuildingColor(BuildingType type)
{
    switch (type)
    {
        case BUILDING_EXTRACTOR: return COLOR_EXTRACT;
        case BUILDING_BELT:      return COLOR_BELT;
        case BUILDING_CUTTER:    return COLOR_CUTTER;
        case BUILDING_ROTATER:   return COLOR_ROTATER;
        case BUILDING_PAINTER:   return COLOR_PAINTER;
        case BUILDING_MIXER:     return COLOR_MIXER;
        case BUILDING_STACKER:   return COLOR_STACKER;
        case BUILDING_BALANCER:  return COLOR_BALANCER;
        case BUILDING_TRASH:     return COLOR_TRASH;
        default:                 return RGB15(10, 10, 10);
    }
}

static void drawGrid(const GameState *game)
{
    int zoom = game->world.zoom;

    if (zoom < 1) zoom = 1;
    if (zoom > 3) zoom = 3;

    int cellPixels = GRID_SIZE * zoom;

    int startX = 128 -
        (game->world.camera.x * cellPixels) % cellPixels;

    int startY = 96 -
        (game->world.camera.y * cellPixels) % cellPixels;

    for (int x = startX; x < SCREEN_W; x += cellPixels)
        fillRect(x, 0, 1, SCREEN_H, COLOR_GRID);

    for (int y = startY; y < SCREEN_H; y += cellPixels)
        fillRect(0, y, SCREEN_W, 1, COLOR_GRID);
}

static void drawBuildings(const GameState *game)
{
    int zoom = game->world.zoom;

    if (zoom < 1) zoom = 1;
    if (zoom > 3) zoom = 3;

    int cellPixels = GRID_SIZE * zoom;

    for (int i = 0; i < game->factory.building_count; i++)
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

        int x = 128 +
            (building->x - game->world.camera.x) * cellPixels;

        int y = 96 +
            (building->y - game->world.camera.y) * cellPixels;

        int w = width * cellPixels;
        int h = height * cellPixels;

        if (x >= SCREEN_W || y >= SCREEN_H ||
            x + w <= 0 || y + h <= 0)
            continue;

        fillRect(
            x + 1, y + 1,
            w > 2 ? w - 2 : 1,
            h > 2 ? h - 2 : 1,
            getBuildingColor((BuildingType)building->type)
        );
    }
}

void renderInit(void)
{
    videoSetMode(MODE_5_2D);
    videoSetModeSub(MODE_0_2D);

    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);

    bottomBg = bgInitHidden(
        2,
        BgType_Bmp16,
        BgSize_B16_256x256,
        0,
        0
    );

    bottomPixels = (u16 *)bgGetGfxPtr(bottomBg);

    for (int i = 0; i < 256 * 256; i++)
        bottomPixels[i] = COLOR_BG | BIT(15);

    bgShow(bottomBg);
}

void renderFactory(const GameState *game)
{
    if (game == 0 || bottomPixels == 0)
        return;

    fillRect(0, 0, 256, 192, COLOR_BG);

    drawGrid(game);
    drawBuildings(game);
}

void renderControls(const GameState *game)
{
    (void)game;
}

void renderUpdate(void)
{
    swiWaitForVBlank();
}
