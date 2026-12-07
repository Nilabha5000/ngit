
#ifndef FILE_LIST_H
#define FILE_LIST_H

#include <stddef.h>

typedef struct {
    char **paths;
    size_t size;
    size_t capacity;
} FileList;

/* Initialize the list */
int filelist_init(FileList *list);

/* Append a filename (the list makes its own copy) */
int filelist_append(FileList *list, const char *path);

/* Get a filename by index */
const char *filelist_get(const FileList *list, size_t index);

/* Check whether a filename exists */
int filelist_contains(const FileList *list, const char *path);

/* Remove a filename by index */
int filelist_remove(FileList *list, size_t index);

/* Free all allocated memory */
void filelist_free(FileList *list);

#endif
