#include "shape.h"

void shapeInit(ShapeData *shape)
{
    if (shape == 0)
        return;

    shape->layer_count = 0;

    for (int layer = 0; layer < SHAPE_MAX_LAYERS; layer++)
    {
        for (int quadrant = 0; quadrant < SHAPE_QUADRANTS; quadrant++)
        {
            shape->layer[layer].part[quadrant].shape = 0;
            shape->layer[layer].part[quadrant].color = 0;
        }
    }
}

int shapeIsEmpty(const ShapeData *shape)
{
    if (shape == 0)
        return 1;

    for (int layer = 0; layer < SHAPE_MAX_LAYERS; layer++)
    {
        for (int quadrant = 0; quadrant < SHAPE_QUADRANTS; quadrant++)
        {
            if (shape->layer[layer].part[quadrant].shape != 0)
                return 0;
        }
    }

    return 1;
}

int shapeIsValid(const ShapeData *shape)
{
    if (shape == 0)
        return 0;

    if (shape->layer_count > SHAPE_MAX_LAYERS)
        return 0;

    for (int layer = 0; layer < SHAPE_MAX_LAYERS; layer++)
    {
        for (int quadrant = 0; quadrant < SHAPE_QUADRANTS; quadrant++)
        {
            unsigned char type =
                shape->layer[layer].part[quadrant].shape;

            unsigned char color =
                shape->layer[layer].part[quadrant].color;

            if (type == 0 && color == 0)
                continue;

            if (type < SHAPE_CIRCLE || type > SHAPE_STAR)
                return 0;

            if (color < COLOR_RED || color > COLOR_UNCOLORED)
                return 0;

            if (layer >= shape->layer_count)
                return 0;
        }
    }

    return 1;
}

void shapeRemoveEmptyTopLayers(ShapeData *shape)
{
    if (shape == 0)
        return;

    if (shape->layer_count > SHAPE_MAX_LAYERS)
        shape->layer_count = SHAPE_MAX_LAYERS;

    while (shape->layer_count > 0)
    {
        int top = shape->layer_count - 1;
        int empty = 1;

        for (int quadrant = 0; quadrant < SHAPE_QUADRANTS; quadrant++)
        {
            if (shape->layer[top].part[quadrant].shape != 0)
            {
                empty = 0;
                break;
            }
        }

        if (!empty)
            break;

        shape->layer_count--;
    }
}