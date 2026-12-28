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

    input->touch_pressed = 0;
    input->touch_released = 0;

    unsigned char current_touch =
        (input->held & KEY_TOUCH) ? 1 : 0;

    input->touch_pressed =
        (current_touch && !input->previous_touch);

    input->touch_released =
        (!current_touch && input->previous_touch);

    if (current_touch)
    {
        touchPosition touch;
        touchRead(&touch);

        input->touch_x = touch.px;
        input->touch_y = touch.py;
    }
    else
    {
        input->touch_x = -1;
        input->touch_y = -1;
    }

    input->touching = current_touch;
    input->previous_touch = current_touch;
}