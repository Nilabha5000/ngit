#ifndef INDEX_H
#define INDEX_H
#include "obj_map.h"
#include "hash.h"
typedef struct {
    unsigned int mode;
    char hash[HASH_SIZE+1];
    char *path;
    int seen;
} IndexEntry;

typedef struct{
     struct obj_table *entries;
} IndexTable;
int init_index(void);
int load_indexes(IndexTable *idxtbl);
int update_index(IndexTable *idxTbl, const char *path , char *hash);
int add_index(IndexTable *idxtbl , unsigned int mode , const char *hash, const char *path);
int write_index(IndexTable *idxtbl);
void free_entries(IndexTable *idxtbl);
#endif