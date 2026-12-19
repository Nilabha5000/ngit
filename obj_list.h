
#ifndef OBJ_LIST_H
#define OBJ_LIST_H

#include <stddef.h>

typedef struct {
    void **data;
    size_t size;
    size_t capacity;
    void (*deallocate)(void *);
} ObjList;

/* Initialize the list */
int objlist_init(ObjList *list, void (*deallocate)(void *));

/* Append a object (the list makes its own copy) */
int objlist_append(ObjList *list, void* obj);

/* Get a object by index */
const void *objlist_get(const ObjList *list, size_t index);

/* Remove an object by index */
int objlist_remove(ObjList *list, size_t index);

/* Free all allocated memory */
void objlist_free(ObjList *list);

#endif
