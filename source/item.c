#include "item.h"
#include "shape_color.h"

void itemInit(Item *item)
{
    if (item == 0)
        return;

    item->type = ITEM_NONE;
    item->id = 0;

    shapeInit(&item->data.shape);
}

int itemIsValid(const Item *item)
{
    if (item == 0)
        return 0;

    switch (item->type)
    {
        case ITEM_SHAPE:
            return shapeIsValid(&item->data.shape) &&
                   item->data.shape.layer_count > 0;

        case ITEM_COLOR:
            return shapeColorIsValid(item->data.color);

        default:
            return 0;
    }
}

int itemCopy(
    const Item *source,
    Item *destination
)
{
    if (source == 0 || destination == 0)
        return 0;

    if (source == destination)
        return itemIsValid(source);

    if (!itemIsValid(source))
        return 0;

    *destination = *source;

    return 1;
}