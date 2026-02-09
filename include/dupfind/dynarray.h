#ifndef DUPFIND_DYNARRAY_H
#define DUPFIND_DYNARRAY_H

#include <stddef.h>

typedef struct {
    void   *data;
    size_t  count;
    size_t  capacity;
    size_t  elem_size;
} dynarray;

void  dynarray_init(dynarray *da, size_t elem_size);
int   dynarray_push(dynarray *da, const void *elem);
void *dynarray_get(dynarray *da, size_t i);
void  dynarray_sort(dynarray *da, int (*cmp)(const void *, const void *));
void  dynarray_free(dynarray *da);
void  dynarray_clear(dynarray *da);

#endif
