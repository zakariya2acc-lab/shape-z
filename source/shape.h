#ifndef SHAPE_H
#define SHAPE_H

#define SHAPE_MAX_LAYERS 4
#define SHAPE_QUADRANTS 4

typedef enum {
    SHAPE_NONE = 0,
    SHAPE_CIRCLE,
    SHAPE_RECTANGLE,
    SHAPE_WINDMILL,
    SHAPE_STAR
} ShapeType;

typedef enum {
    COLOR_NONE = 0,
    COLOR_RED,
    COLOR_GREEN,
    COLOR_BLUE,
    COLOR_YELLOW,
    COLOR_PURPLE,
    COLOR_CYAN,
    COLOR_WHITE,
    COLOR_UNCOLORED
} ShapeColor;

typedef struct {
    unsigned char shape;
    unsigned char color;
} ShapePart;

typedef struct {
    ShapePart part[SHAPE_QUADRANTS];
} ShapeLayer;

typedef struct {
    ShapeLayer layer[SHAPE_MAX_LAYERS];
    unsigned char layer_count;
} ShapeData;

void shapeInit(ShapeData *shape);

int shapeIsEmpty(const ShapeData *shape);

int shapeIsValid(const ShapeData *shape);

void shapeRemoveEmptyTopLayers(ShapeData *shape);

#endif