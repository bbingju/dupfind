#include "dupfind/dynarray.h"

#include <stdlib.h>
#include <string.h>

void dynarray_init(dynarray *da, size_t elem_size)
{
    da->data = NULL;
    da->count = 0;
    da->capacity = 0;
    da->elem_size = elem_size;
}

int dynarray_push(dynarray *da, const void *elem)
{
    if (da->count == da->capacity) {
        size_t new_cap = da->capacity == 0 ? 16 : da->capacity * 2;
        void *new_data = realloc(da->data, new_cap * da->elem_size);
        if (!new_data)
            return -1;
        da->data = new_data;
        da->capacity = new_cap;
    }
    memcpy((char *)da->data + da->count * da->elem_size, elem, da->elem_size);
    da->count++;
    return 0;
}

void *dynarray_get(dynarray *da, size_t i)
{
    if (i >= da->count)
        return NULL;
    return (char *)da->data + i * da->elem_size;
}

void dynarray_sort(dynarray *da, int (*cmp)(const void *, const void *))
{
    if (da->count > 1)
        qsort(da->data, da->count, da->elem_size, cmp);
}

void dynarray_free(dynarray *da)
{
    free(da->data);
    da->data = NULL;
    da->count = 0;
    da->capacity = 0;
}

void dynarray_clear(dynarray *da)
{
    da->count = 0;
}
