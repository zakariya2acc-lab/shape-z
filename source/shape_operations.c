#include "shape_operations.h"

static int rotateShape(
    const ShapeData *input,
    ShapeData *output,
    int turns
)
{
    if (input == 0 || output == 0)
        return 0;

    if (!shapeIsValid(input))
        return 0;

    ShapeData result;
    shapeInit(&result);

    result.layer_count = input->layer_count;

    for (int layer = 0; layer < input->layer_count; layer++)
    {
        for (int quadrant = 0; quadrant < SHAPE_QUADRANTS; quadrant++)
        {
            int destination =
                (quadrant + turns) % SHAPE_QUADRANTS;

            result.layer[layer].part[destination] =
                input->layer[layer].part[quadrant];
        }
    }

    *output = result;
    return 1;
}

int shapeRotateCW(
    const ShapeData *input,
    ShapeData *output
)
{
    return rotateShape(input, output, 1);
}

int shapeRotateCCW(
    const ShapeData *input,
    ShapeData *output
)
{
    return rotateShape(input, output, 3);
}

int shapeRotate180(
    const ShapeData *input,
    ShapeData *output
)
{
    return rotateShape(input, output, 2);
}

int shapeCut(
    const ShapeData *input,
    ShapeData *right,
    ShapeData *left
)
{
    if (input == 0 || right == 0 || left == 0)
        return 0;

    if (right == left || !shapeIsValid(input))
        return 0;

    ShapeData rightResult;
    ShapeData leftResult;

    shapeInit(&rightResult);
    shapeInit(&leftResult);

    rightResult.layer_count = input->layer_count;
    leftResult.layer_count = input->layer_count;

    for (int layer = 0; layer < input->layer_count; layer++)
    {
        /* Right half: quadrants 0 and 1. */
        rightResult.layer[layer].part[0] =
            input->layer[layer].part[0];

        rightResult.layer[layer].part[1] =
            input->layer[layer].part[1];

        /* Left half: quadrants 2 and 3. */
        leftResult.layer[layer].part[2] =
            input->layer[layer].part[2];

        leftResult.layer[layer].part[3] =
            input->layer[layer].part[3];
    }

    shapeRemoveEmptyTopLayers(&rightResult);
    shapeRemoveEmptyTopLayers(&leftResult);

    *right = rightResult;
    *left = leftResult;

    return 1;
}