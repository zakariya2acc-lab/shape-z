#include "shape_operations.h"

static int rotateShape(
    const ShapeData *input,
    ShapeData *output,
    int turns
)
{
    if (input == 0 || output == 0 || !shapeIsValid(input))
        return 0;

    ShapeData result;
    shapeInit(&result);
    result.layer_count = input->layer_count;

    for (int layer = 0; layer < input->layer_count; layer++)
    {
        for (int quadrant = 0; quadrant < SHAPE_QUADRANTS; quadrant++)
        {
            int x = quadrant & 1;
            int y = quadrant >> 1;

            for (int turn = 0; turn < (turns & 3); turn++)
            {
                int nextX = 1 - y;
                int nextY = x;
                x = nextX;
                y = nextY;
            }

            int destination = y * 2 + x;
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
    int cutter_rotation,
    ShapeData *first,
    ShapeData *second
)
{
    if (input == 0 || first == 0 || second == 0 ||
        first == second || cutter_rotation < 0 || cutter_rotation > 3 ||
        !shapeIsValid(input))
        return 0;

    ShapeData firstResult;
    ShapeData secondResult;
    shapeInit(&firstResult);
    shapeInit(&secondResult);

    firstResult.layer_count = input->layer_count;
    secondResult.layer_count = input->layer_count;

    for (int layer = 0; layer < input->layer_count; layer++)
    {
        for (int quadrant = 0; quadrant < SHAPE_QUADRANTS; quadrant++)
        {
            int x = quadrant & 1;
            int y = quadrant >> 1;

            /*
             * Output 1 is the left half for horizontal output lanes,
             * or the top half for vertical output lanes.
             */
            if ((cutter_rotation & 1) == 0)
            {
                if (x == 0)
                    firstResult.layer[layer].part[quadrant] =
                        input->layer[layer].part[quadrant];
                else
                    secondResult.layer[layer].part[quadrant] =
                        input->layer[layer].part[quadrant];
            }
            else
            {
                if (y == 0)
                    firstResult.layer[layer].part[quadrant] =
                        input->layer[layer].part[quadrant];
                else
                    secondResult.layer[layer].part[quadrant] =
                        input->layer[layer].part[quadrant];
            }
        }
    }

    shapeRemoveEmptyTopLayers(&firstResult);
    shapeRemoveEmptyTopLayers(&secondResult);

    *first = firstResult;
    *second = secondResult;
    return 1;
}

