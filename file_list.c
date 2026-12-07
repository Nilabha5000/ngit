#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "file_list.h"

#define INITIAL_CAPACITY 4

int filelist_init(FileList *list) {

    if (list == NULL)
        return 0;

    list->paths = malloc(INITIAL_CAPACITY * sizeof(char *));

    if (list->paths == NULL)
        return 0;

    list->size = 0;
    list->capacity = INITIAL_CAPACITY;

    return 1;
}

static int filelist_resize(FileList *list) {

    if (list == NULL)
        return 0;

    if (list->capacity > SIZE_MAX / 2 / sizeof(char *))
        return 0;

    size_t new_capacity = list->capacity * 2;

    char **new_paths = realloc(
        list->paths,
        new_capacity * sizeof(char *)
    );

    if (new_paths == NULL)
        return 0;

    list->paths = new_paths;
    list->capacity = new_capacity;

    return 1;
}

int filelist_append(FileList *list, const char *path) {

    if (list == NULL || path == NULL)
        return 0;

    if (list->size == list->capacity) {
        if (!filelist_resize(list))
            return 0;
    }

    char *copy = strdup(path);

    if (copy == NULL)
        return 0;

    list->paths[list->size] = copy;
    list->size++;

    return 1;
}

const char *filelist_get(const FileList *list, size_t index) {

    if (list == NULL || index >= list->size)
        return NULL;

    return list->paths[index];
}

int filelist_contains(const FileList *list, const char *path) {

    if (list == NULL || path == NULL)
        return 0;

    for (size_t i = 0; i < list->size; i++) {

        if (strcmp(list->paths[i], path) == 0)
            return 1;
    }

    return 0;
}

int filelist_remove(FileList *list, size_t index) {

    if (list == NULL || index >= list->size)
        return 0;

    free(list->paths[index]);

    for (size_t i = index; i + 1 < list->size; i++) {
        list->paths[i] = list->paths[i + 1];
    }

    list->size--;

    return 1;
}



void filelist_free(FileList *list) {

    if (list == NULL)
        return;

    for (size_t i = 0; i < list->size; i++) {
        free(list->paths[i]);
    }

    free(list->paths);

    list->paths = NULL;
    list->size = 0;
    list->capacity = 0;
}
