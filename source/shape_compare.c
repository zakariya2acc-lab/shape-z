#include "shape_compare.h"

int shapeLayerEquals(
    const ShapeLayer *first,
    const ShapeLayer *second
)
{
    if (first == 0 || second == 0)
        return 0;

    for (int i = 0; i < SHAPE_QUADRANTS; i++)
    {
        if (first->part[i].shape != second->part[i].shape)
            return 0;

        if (first->part[i].color != second->part[i].color)
            return 0;
    }

    return 1;
}

int shapeEquals(
    const ShapeData *first,
    const ShapeData *second
)
{
    if (first == 0 || second == 0)
        return 0;

    if (!shapeIsValid(first) || !shapeIsValid(second))
        return 0;

    if (first->layer_count != second->layer_count)
        return 0;

    for (int i = 0; i < first->layer_count; i++)
    {
        if (!shapeLayerEquals(
            &first->layer[i],
            &second->layer[i]))
        {
            return 0;
        }
    }

    return 1;
}

int shapeCopy(
    const ShapeData *source,
    ShapeData *destination
)
{
    if (source == 0 || destination == 0)
        return 0;

    if (!shapeIsValid(source))
        return 0;

    if (source == destination)
        return 1;

    *destination = *source;

    return 1;
}