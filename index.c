#include "index.h"
#include "hash.h"
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <limits.h>
int init_index(void){

    FILE *indexFile = fopen(".ngit/index", "r");

    if(!indexFile){
        indexFile = fopen(".ngit/index", "w");
        if(!indexFile) return 0;
        fclose(indexFile);
        return 1;
    }
    fclose(indexFile);
    return 1;
}

int load_indexes(IndexTable *idxtbl){

    if(idxtbl == NULL){
        perror("NULL index table");
        return 0;
    }

    FILE *indexFile = fopen(".ngit/index", "r");

    if(!indexFile){
        perror("index file does not exist");
        return 0;
    }
    
    idxtbl->entries = create_table();

    if(idxtbl->entries == NULL){
        perror("failed to initialize Index table");
        return 0;
    }
    char line[1024];
    
    while(fgets(line,1024,indexFile) != NULL){
        line[strcspn(line, "\r\n")] = '\0';   
        char *token_mode = strtok(line," ");
        char *hash_token = strtok(NULL , " ");
        char *path_token = strtok(NULL, "\0");

        if(!token_mode || !hash_token || !path_token){
            fprintf(stderr, "invild tokens\n");
            free_entries(idxtbl);
            destroy_obj_table(idxtbl->entries);
            fclose(indexFile);
            return 0;
        }
        char *endptr;
        unsigned long val = strtoul(token_mode, &endptr, 8);

        unsigned int mode = (unsigned int )val;

        IndexEntry *idxentry = malloc(sizeof(IndexEntry));

        if(idxentry == NULL){
            perror("failed to allocate index entry");
            free_entries(idxtbl);
            destroy_obj_table(idxtbl->entries);
            fclose(indexFile);
            return 0;
        }

        idxentry->mode = mode;
        idxentry->seen = 0;
        if(!validate_hash(hash_token)){
            free(idxentry);
            destroy_obj_table(idxtbl->entries);
            fclose(indexFile);
            return 0;
        }
        strcpy(idxentry->hash, hash_token);
        idxentry->path = strdup(path_token);
        
        if(idxentry->path == NULL){
            free(idxentry);
            destroy_obj_table(idxtbl->entries);
            fclose(indexFile);
            return 0;
        }


        if(insert_obj(idxtbl->entries,path_token, idxentry) == 0){
            perror("failed to insert entry");
            free_entries(idxtbl);
            destroy_obj_table(idxtbl->entries);
            fclose(indexFile);
            return 0;
        }
    }

    fclose(indexFile);
    
    return 1;
}

void free_entries(IndexTable *idxtbl){

    if(idxtbl == NULL || idxtbl->entries == NULL){
        return;
    }
    
    for(struct bucket_list *i = idxtbl->entries->begin; i != NULL; i = i->next){

        for(struct bucket *j = i->start; j != NULL; j = j->next){

            IndexEntry *idxentry = (IndexEntry *)j->value;
            free(idxentry->path);
            free(idxentry);
        }
    }

}

int update_index(IndexTable *idxTbl, const char *path , char *hash){

    if(!idxTbl || !path || !hash){
        perror("empty field");
        return 0;
    }
    
    if(!validate_hash(hash)){
        perror("In approapriate hash");
        return 0;
    }
    IndexEntry *idxentry = (IndexEntry*)get_obj(idxTbl->entries,path);

    if(!idxentry){
        perror("index entry not found");
        return 0;
    }

    strcpy(idxentry->hash, hash);

    idxentry->hash[HASH_SIZE] = '\0';

    return 1;
}

int write_index(IndexTable *idxtbl){

    if(!idxtbl || !idxtbl->entries){
        fprintf(stderr, "empty field\n");
        return 0;
    }

    FILE *indexFile = fopen(".ngit/index", "w");

    if(!indexFile){
        fprintf(stderr, "failed to open file");
        return 0;
    }

    for(struct bucket_list *i = idxtbl->entries->begin; i != NULL; i = i->next){

        for(struct bucket *j = i->start; j != NULL; j = j->next){

            IndexEntry *idxentry = (IndexEntry *)j->value;
            fprintf(indexFile,"%o %s %s\n", idxentry->mode,idxentry->hash, idxentry->path);
        }
    }

    fclose(indexFile);

    return 1;
}

int add_index(IndexTable *idxtbl , unsigned int mode , const char *hash, const char *path){

    if(!idxtbl || !idxtbl->entries || !hash || !path){
        fprintf(stderr, "empty field\n");
        return 0;
    }
    
    if(!validate_hash(hash)){
        fprintf(stderr, "in appropiate hash\n");
        return 0;
    }

    IndexEntry *idxentry = malloc(sizeof(IndexEntry));

    if(!idxentry){
        perror("index entry allocation failed");
        return 0;
    }

    idxentry->mode = mode;
    idxentry->seen = 0;
    if((idxentry->path = strdup(path)) == NULL){
        perror("path allocation for index entry failed");
        free(idxentry);
        return 0;
    }

    strcpy(idxentry->hash , hash);

    if(insert_obj(idxtbl->entries, path , idxentry) == 0){

        perror("failed to insert in Index table");
        free(idxentry->path);
        free(idxentry);
        return 0;
    }
    
    return 1;
}