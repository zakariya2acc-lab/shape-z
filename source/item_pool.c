#include "item_pool.h"

void itemPoolInit(ItemPool *pool)
{
    if (pool == 0)
        return;

    pool->item_count = 0;
    pool->next_item_id = 1;

    for (int i = 0; i < MAX_ITEMS; i++)
    {
        itemInit(&pool->items[i]);
        pool->active[i] = 0;
    }
}

int itemPoolCreate(
    ItemPool *pool,
    const Item *source
)
{
    if (pool == 0 || source == 0)
        return 0;

    if (!itemIsValid(source))
        return 0;

    if (pool->item_count >= MAX_ITEMS)
        return 0;

    for (int i = 0; i < MAX_ITEMS; i++)
    {
        if (!pool->active[i])
        {
            Item newItem;

            if (!itemCopy(source, &newItem))
                return 0;

            if (pool->next_item_id == 0)
                pool->next_item_id = 1;

            newItem.id = pool->next_item_id++;

            pool->items[i] = newItem;
            pool->active[i] = 1;
            pool->item_count++;

            return 1;
        }
    }

    return 0;
}

Item *itemPoolGet(
    ItemPool *pool,
    unsigned int id
)
{
    if (pool == 0 || id == 0)
        return 0;

    for (int i = 0; i < MAX_ITEMS; i++)
    {
        if (pool->active[i] &&
            pool->items[i].id == id)
        {
            return &pool->items[i];
        }
    }

    return 0;
}

int itemPoolRemove(
    ItemPool *pool,
    unsigned int id
)
{
    if (pool == 0 || id == 0)
        return 0;

    for (int i = 0; i < MAX_ITEMS; i++)
    {
        if (pool->active[i] &&
            pool->items[i].id == id)
        {
            itemInit(&pool->items[i]);
            pool->active[i] = 0;

            if (pool->item_count > 0)
                pool->item_count--;

            return 1;
        }
    }

    return 0;
}