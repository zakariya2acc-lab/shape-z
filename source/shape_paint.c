#include "shape_paint.h"
#include "shape_color.h"

int shapePaint(
    const ShapeData *input,
    ShapeColor color,
    ShapeData *output
)
{
    if (input == 0 || output == 0)
        return 0;

    if (!shapeIsValid(input))
        return 0;

    if (!shapeColorIsValid(color))
        return 0;

    ShapeData result = *input;

    for (int layer = 0; layer < result.layer_count; layer++)
    {
        for (int quadrant = 0; quadrant < SHAPE_QUADRANTS; quadrant++)
        {
            if (result.layer[layer].part[quadrant].shape != 0)
            {
                result.layer[layer].part[quadrant].color =
                    (unsigned char)color;
            }
        }
    }

    *output = result;
    return 1;
}

int shapePaintQuadrant(
    const ShapeData *input,
    unsigned char quadrant,
    ShapeColor color,
    ShapeData *output
)
{
    if (input == 0 || output == 0)
        return 0;

    if (!shapeIsValid(input))
        return 0;

    if (quadrant >= SHAPE_QUADRANTS)
        return 0;

    if (!shapeColorIsValid(color))
        return 0;

    ShapeData result = *input;

    for (int layer = 0; layer < result.layer_count; layer++)
    {
        if (result.layer[layer].part[quadrant].shape != 0)
        {
            result.layer[layer].part[quadrant].color =
                (unsigned char)color;
        }
    }

    *output = result;
    return 1;
}