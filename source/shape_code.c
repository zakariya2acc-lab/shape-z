#include "shape_code.h"

static int decodeShape(char code)
{
    switch (code)
    {
        case 'C': return SHAPE_CIRCLE;
        case 'R': return SHAPE_RECTANGLE;
        case 'W': return SHAPE_WINDMILL;
        case 'S': return SHAPE_STAR;
        default: return SHAPE_NONE;
    }
}

static int decodeColor(char code)
{
    switch (code)
    {
        case 'r': return COLOR_RED;
        case 'g': return COLOR_GREEN;
        case 'b': return COLOR_BLUE;
        case 'y': return COLOR_YELLOW;
        case 'p': return COLOR_PURPLE;
        case 'c': return COLOR_CYAN;
        case 'w': return COLOR_WHITE;
        case 'u': return COLOR_UNCOLORED;
        default: return COLOR_NONE;
    }
}

static char encodeShape(unsigned char shape)
{
    switch (shape)
    {
        case SHAPE_CIRCLE: return 'C';
        case SHAPE_RECTANGLE: return 'R';
        case SHAPE_WINDMILL: return 'W';
        case SHAPE_STAR: return 'S';
        default: return '-';
    }
}

static char encodeColor(unsigned char color)
{
    switch (color)
    {
        case COLOR_RED: return 'r';
        case COLOR_GREEN: return 'g';
        case COLOR_BLUE: return 'b';
        case COLOR_YELLOW: return 'y';
        case COLOR_PURPLE: return 'p';
        case COLOR_CYAN: return 'c';
        case COLOR_WHITE: return 'w';
        case COLOR_UNCOLORED: return 'u';
        default: return '-';
    }
}

int shapeParseCode(const char *code, ShapeData *shape)
{
    if (code == 0 || shape == 0)
        return 0;

    shapeInit(shape);

    int layer = 0;
    int quadrant = 0;
    int position = 0;

    while (code[position] != '\0')
    {
        if (code[position] == ':')
        {
            if (quadrant != 4 || layer >= SHAPE_MAX_LAYERS - 1)
                return 0;

            layer++;
            quadrant = 0;
            position++;
            continue;
        }

        if (quadrant >= 4)
            return 0;

        char shapeCode = code[position];
        char colorCode = code[position + 1];

        if (shapeCode == '\0' || colorCode == '\0')
            return 0;

        if (shapeCode == '-' && colorCode == '-')
        {
            shape->layer[layer].part[quadrant].shape = 0;
            shape->layer[layer].part[quadrant].color = 0;
        }
        else
        {
            int decodedShape = decodeShape(shapeCode);
            int decodedColor = decodeColor(colorCode);

            if (decodedShape == SHAPE_NONE ||
                decodedColor == COLOR_NONE)
            {
                shapeInit(shape);
                return 0;
            }

            shape->layer[layer].part[quadrant].shape =
                (unsigned char)decodedShape;

            shape->layer[layer].part[quadrant].color =
                (unsigned char)decodedColor;
        }

        quadrant++;
        position += 2;
    }

    if (quadrant != 4)
    {
        shapeInit(shape);
        return 0;
    }

    shape->layer_count = (unsigned char)(layer + 1);

    return shapeIsValid(shape);
}

int shapeFormatCode(
    const ShapeData *shape,
    char *buffer,
    unsigned int buffer_size
)
{
    if (shape == 0 || buffer == 0)
        return 0;

    if (!shapeIsValid(shape) || shape->layer_count == 0)
        return 0;

    unsigned int required =
        (unsigned int)(shape->layer_count * 8 +
        shape->layer_count - 1 + 1);

    if (buffer_size < required)
        return 0;

    unsigned int output = 0;

    for (int layer = 0; layer < shape->layer_count; layer++)
    {
        if (layer > 0)
            buffer[output++] = ':';

        for (int quadrant = 0; quadrant < 4; quadrant++)
        {
            const ShapePart *part =
                &shape->layer[layer].part[quadrant];

            if (part->shape == 0)
            {
                buffer[output++] = '-';
                buffer[output++] = '-';
            }
            else
            {
                buffer[output++] = encodeShape(part->shape);
                buffer[output++] = encodeColor(part->color);
            }
        }
    }

    buffer[output] = '\0';

    return 1;
}