#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "obj_list.h"

#define INITIAL_CAPACITY 4

int objlist_init(ObjList *list, void (*deallocate)(void *)) {

    if (list == NULL)
        return 0;

    list->data = malloc(INITIAL_CAPACITY * sizeof(void *));

    if (list->data == NULL)
        return 0;

    list->size = 0;
    list->capacity = INITIAL_CAPACITY;
    list->deallocate = deallocate;
    return 1;
}

static int objlist_resize(ObjList *list) {

    if (list == NULL)
        return 0;

    if (list->capacity > SIZE_MAX / 2)
        return 0;

    size_t new_capacity = list->capacity * 2;

    void **new_objs = realloc(
        list->data,
        new_capacity * sizeof(void *)
    );

    if (new_objs == NULL)
        return 0;

    list->data = new_objs;
    list->capacity = new_capacity;

    return 1;
}

int objlist_append(ObjList *list, void *obj) {

    if (list == NULL || obj == NULL)
        return 0;

    if (list->size == list->capacity) {
        if (!objlist_resize(list))
            return 0;
    }

    list->data[list->size] = obj;
    list->size++;

    return 1;
}

const void *objlist_get(const ObjList *list, size_t index) {

    if (list == NULL || index >= list->size)
        return NULL;

    return list->data[index];
}



int objlist_remove(ObjList *list, size_t index) {

    if (list == NULL || index >= list->size)
        return 0;

    
    if(list->deallocate != NULL){
        list->deallocate(list->data[index]);
    }

    for (size_t i = index; i + 1 < list->size; i++) {
        list->data[i] = list->data[i + 1];
    }

    list->size--;

    return 1;
}



void objlist_free(ObjList *list) {

    if (list == NULL)
        return;
    
    if(list->deallocate != NULL){
        for (size_t i = 0; i < list->size; i++) {
            list->deallocate(list->data[i]);
        }
    }
    

    free(list->data);

    list->data = NULL;
    list->size = 0;
    list->capacity = 0;
    list->deallocate = NULL;
}
