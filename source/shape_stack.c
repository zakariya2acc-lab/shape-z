#include "shape_stack.h"

int shapeCanFlattenLayers(
    const ShapeLayer *bottom,
    const ShapeLayer *top
)
{
    if (bottom == 0 || top == 0)
        return 0;

    for (int i = 0; i < SHAPE_QUADRANTS; i++)
    {
        if (bottom->part[i].shape != 0 &&
            top->part[i].shape != 0)
        {
            return 0;
        }
    }

    return 1;
}

int shapeFlattenLayers(
    const ShapeLayer *bottom,
    const ShapeLayer *top,
    ShapeLayer *output
)
{
    if (bottom == 0 || top == 0 || output == 0)
        return 0;

    if (!shapeCanFlattenLayers(bottom, top))
        return 0;

    ShapeLayer result = *bottom;

    for (int i = 0; i < SHAPE_QUADRANTS; i++)
    {
        if (result.part[i].shape == 0)
            result.part[i] = top->part[i];
    }

    *output = result;
    return 1;
}

int shapeStack(
    const ShapeData *bottom,
    const ShapeData *top,
    ShapeData *output
)
{
    if (bottom == 0 || top == 0 || output == 0)
        return 0;

    if (output == bottom || output == top)
        return 0;

    if (!shapeIsValid(bottom) || !shapeIsValid(top))
        return 0;

    ShapeData result;
    shapeInit(&result);

    result = *bottom;

    for (int layer = 0; layer < top->layer_count; layer++)
    {
        const ShapeLayer *incoming =
            &top->layer[layer];

        if (shapeIsEmpty(top))
            continue;

        int lastLayer = result.layer_count - 1;

        if (result.layer_count > 0 &&
            shapeCanFlattenLayers(
                &result.layer[lastLayer],
                incoming))
        {
            ShapeLayer flattened;

            shapeFlattenLayers(
                &result.layer[lastLayer],
                incoming,
                &flattened
            );

            result.layer[lastLayer] = flattened;
        }
        else
        {
            if (result.layer_count >= SHAPE_MAX_LAYERS)
                return 0;

            result.layer[result.layer_count] = *incoming;
            result.layer_count++;
        }
    }

    shapeRemoveEmptyTopLayers(&result);

    if (!shapeIsValid(&result))
        return 0;

    *output = result;
    return 1;
}