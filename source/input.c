#include "input.h"

void inputInit(void)
{
    scanKeys();
}

void inputUpdate(InputState *input)
{
    if (input == 0)
        return;

    scanKeys();

    input->pressed = keysDown();
    input->held = keysHeld();

    touchPosition touch;

    input->touch_pressed = 0;
    input->touch_released = 0;

    if (input->held & KEY_TOUCH)
    {
        touchRead(&touch);

        input->touch_x = touch.px;
        input->touch_y = touch.py;
        input->touching = 1;
    }
    else
    {
        input->touching = 0;
        input->touch_x = -1;
        input->touch_y = -1;
    }

    input->touch_pressed =
        (input->pressed & KEY_TOUCH) ? 1 : 0;
}