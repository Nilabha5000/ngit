#include <openssl/sha.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <string.h>
#include "object.h"
#include "tree.h"
#include "obj_list.h"

void free_tree_entry(void *item){

    TreeEntry *tree_entry = (TreeEntry*)item;
    free(tree_entry->basename);
    free(tree_entry);
}

int is_dir_exist(const char *path){
    struct stat stats;

    // stat() returns 0 if the path exists
    if (stat(path, &stats) == 0) {
        // Check if the existing path is a directory
        return S_ISDIR(stats.st_mode);
    }

    return 0; // Path does not exist
}
int double_capacity(unsigned char **buff , size_t *current_cap){

    if(buff == NULL || current_cap == NULL) return 0;

    unsigned char *temp = realloc(*buff, *current_cap *2);
    if(temp == NULL) return 0;

    *buff = temp;
    *current_cap = *current_cap * 2;

    return 1;
}
unsigned char * get_file_hash(const char *path){
    if(path == NULL) return NULL;
     
     //open the file.
    int fd = open(path, O_RDONLY);
   
    if(fd == -1){
        return NULL;
    }

    //calculating the size of file contents.
    off_t size = lseek(fd, 0, SEEK_END);

    if (size == (off_t)-1) {
        perror("lseek");
        close(fd);
        return NULL;
    }

    if (lseek(fd, 0, SEEK_SET) == (off_t)-1) {  // Return to beginning
       perror("lseek");
       close(fd);
       return NULL;
    }
    //allocating the buffer for content.
    unsigned char *content = malloc(size);

    if(content == NULL){
        perror("content buffer allocation failed");
        return NULL;
    }
    //read the contents of file.
    if(read(fd , content, (size_t)size) < 0){
        perror("read failed");
        close(fd);
        free(content);
        return NULL;
    }
    close(fd);
    
    size_t blobsize = 0;
    unsigned char *blob = create_object(content,(size_t)size, &blobsize);
    
    if(blob == NULL){
        free(content);
        return NULL;
    }
    
    unsigned char *rawhash = malloc(20);

    if(rawhash == NULL) return NULL;
    SHA1(blob, blobsize, rawhash);
    char hash_hex[41] = {0};
    //converting the object hash into hex decimal form
    for(int i = 0; i < SHA_DIGEST_LENGTH; ++i){
        snprintf(hash_hex + i * 2, 3, "%02x", rawhash[i]);
    }
    hash_hex[40] = '\0';
    if(save_object(blob , blobsize, hash_hex ) == 0){
        fprintf(stderr,"failed to save %s blob\n", hash_hex);
    }
    free(content);
    free(blob);

    return rawhash;

}

int cmp(const void *a, const void *b){
       
    const TreeEntry *te1 = *(const TreeEntry* const*)a;
    const TreeEntry *te2 = *(const TreeEntry* const*)b;

    return strcmp(te1->basename, te2->basename);
}
void sort_tree_entries(ObjList *tree_entries){

    if(!tree_entries) return;
    
    qsort(tree_entries->data, tree_entries->size, sizeof(TreeEntry*),cmp);

}
unsigned char *get_tree_data(ObjList *tree_entries, size_t *size){
    
    if(tree_entries == NULL || size == NULL) return NULL;
    size_t tree_data_size = 0;

    size_t cap = 100;
    unsigned char *tree_data = malloc(cap);
    if(tree_data == NULL) return NULL;

    unsigned char *result = NULL;
    for(size_t I = 0; I < tree_entries->size; ++I){
        
        TreeEntry *tree_entry = (TreeEntry*)objlist_get(tree_entries, I);
        
        if(tree_entry == NULL)
          goto free_items;
        char mode[7] = {0};
        int n = snprintf(mode , 7, "%o", tree_entry->mode);
        mode[n] = '\0';
        
        int i = 0;
        //for mode
        while(i < n){
            
            if(tree_data_size >= cap){
                if(!double_capacity(&tree_data, &cap))
                   goto free_items;
            }
            tree_data[tree_data_size++] = mode[i];
            i++;
        }
        
        if(tree_data_size >= cap){
                if(!double_capacity(&tree_data, &cap))
                   goto free_items;
            }
        tree_data[tree_data_size++] = ' ';
        //for basename
        i = 0;
        while(tree_entry->basename[i] != '\0'){
            if(tree_data_size >= cap){
                if(!double_capacity(&tree_data, &cap))
                   goto free_items;
            }
            tree_data[tree_data_size++] = tree_entry->basename[i];
            i++;
        }
        //for NULL charecter
        if(tree_data_size >= cap){
                if(!double_capacity(&tree_data, &cap))
                   goto free_items;
            }
        tree_data[tree_data_size++] = '\0';

        //for 20 bytes sha hash

        i = 0;
        while(i < 20){
            if(tree_data_size >= cap){
                if(!double_capacity(&tree_data, &cap))
                   goto free_items;
            }
            tree_data[tree_data_size++] = tree_entry->rawhash[i];
            i++;
        }
    }
    
    result = tree_data;
    *size = tree_data_size;
    goto on_success; 
    free_items :
    free(tree_data);
    on_success :
    return result;
}
unsigned char * build_tree_recurrsive(const char *path , int *is_empty){
    
    if(path == NULL) return NULL;
    
    ObjList tree_entries = {0};
    DIR *dir = opendir(path);
    
    if(dir == NULL){
        perror("opendir failed");    
        return NULL;
    }
    

    struct dirent *entry = NULL;
    if(objlist_init(&tree_entries , free_tree_entry) == 0){
        perror("failed to initailize obj list for tree entry");
        closedir(dir);
        return NULL;
    }
    struct stat s;
    unsigned char *tree_hash = NULL;
    while((entry = readdir(dir)) != NULL){
        if(strcmp(entry->d_name, ".ngit") == 0 || strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
        char *wholepath = malloc(strlen(path) + strlen(entry->d_name) + 3);
        if(wholepath == NULL){
            perror("malloc");
            goto deallocte_resources;
        }
        sprintf(wholepath , "%s/%s", path, entry->d_name);
         
        if(lstat(wholepath, &s) == -1){
            perror("lstat");
            free(wholepath);
            goto deallocte_resources;
        }
        
        TreeEntry *tree_entry = malloc(sizeof(TreeEntry));
        if(tree_entry == NULL){
            perror("malloc");
            free(wholepath);
            goto deallocte_resources;
        }

        if(S_ISREG(s.st_mode)){
            unsigned char *rawhash = get_file_hash(wholepath);
            if(rawhash == NULL){
                printf("file\n");
                printf("%s\n", wholepath);
                perror("failed to get raw hash");
                free(tree_entry);
                free(wholepath);
                goto deallocte_resources;
            }
            memcpy(tree_entry->rawhash, rawhash, 20);
            free(rawhash);
            tree_entry->mode = 0100644;

            char *basename = strdup(entry->d_name);

            if(basename == NULL){
                perror("failed to allocate memory for basename of tree entry");
                free(tree_entry);
                free(wholepath);
                goto deallocte_resources;
            }

            tree_entry->basename = basename;

            if(objlist_append(&tree_entries,tree_entry) == 0){
                perror("failed to append the tree entry\n");
                free_tree_entry(tree_entry);
                goto deallocte_resources;
            }
        }
        else if(S_ISDIR(s.st_mode)){
            int is_empty_flag = 0;
            unsigned char *rawhash = build_tree_recurrsive(wholepath, &is_empty_flag);
            if(is_empty_flag){
                free(wholepath);
                free(tree_entry);
                continue;
            }
            if(rawhash == NULL){
                perror("failed to get raw hash");
                free(tree_entry);
                free(wholepath);
                goto deallocte_resources;
            }
            memcpy(tree_entry->rawhash, rawhash, 20);
            free(rawhash);
            tree_entry->mode = 040000;

            char *basename = strdup(entry->d_name);

            if(basename == NULL){
                perror("failed to allocate memory for basename of tree entry");
                free(tree_entry);
                free(wholepath);
                goto deallocte_resources;
            }

            tree_entry->basename = basename;

            if(objlist_append(&tree_entries,tree_entry) == 0){
                perror("failed to append the tree entry\n");
                free_tree_entry(tree_entry);
                goto deallocte_resources;
            }
        }

        free(wholepath);
    }
    
    if(tree_entries.size == 0){
        *is_empty = 1;
        goto deallocte_resources;
    }

    sort_tree_entries(&tree_entries);
    size_t tree_data_size = 0;
    unsigned char *tree_data = get_tree_data(&tree_entries, &tree_data_size);

    if(tree_data == NULL){
        goto deallocte_resources;
    }

    if(tree_data_size == 0){
        perror("failed to constuct tree data\n");
        goto deallocte_resources;
    }
    char header[64];
    int header_len = snprintf(header, sizeof(header),"tree %zu",tree_data_size);
    size_t tree_size = (size_t)header_len + tree_data_size +1;
    unsigned char *tree = malloc(tree_size);
    //check if tree allocation fails.
    if(tree == NULL){
        perror("tree allocation failed");
        free(tree_data);
        goto deallocte_resources;
    }

    //copy the contents of header.
    memcpy(tree,header,(size_t)header_len);
    tree[header_len] = '\0';
    //copy the contents of content buffer to tree buffer.
    memcpy(tree + header_len +1 , tree_data, tree_data_size);
    

    tree_hash = malloc(20);

    if(tree_hash == NULL){
        perror("failed to allocate tree hash");
        free(tree_data);
        free(tree);
        goto deallocte_resources;
    }

    SHA1(tree, tree_size, tree_hash);
    char hash_hex[41] = {0};
    //converting the object hash into hex decimal form
    for(int i = 0; i < SHA_DIGEST_LENGTH; ++i){
        snprintf(hash_hex + i * 2, 3, "%02x", tree_hash[i]);
    }
    hash_hex[40] = '\0';
    if(save_object(tree, tree_size, hash_hex) == 0){
        fprintf(stderr, "failed to save tree object\n");
        free(tree_hash);
        tree_hash = NULL;
    }
    free(tree_data);
    free(tree);
    
    deallocte_resources:
    objlist_free(&tree_entries);
    closedir(dir);
    return tree_hash;
}

char *build_tree(const char *path){
       
    if(!path) return NULL;

    if(!is_dir_exist(".ngit")){
        fprintf(stderr, "fatal: not a ngit repository\n");
            return NULL;
    }
    
    int is_empty = 0;
    unsigned char *raw_hash = build_tree_recurrsive(path, &is_empty);

    if(raw_hash == NULL){
        fprintf(stderr, "tree contruction failed\n");
        return NULL;
    }

    char *hash_hex = malloc(41);
    
    if(hash_hex == NULL){
        perror("failed to allocate hashhex");
        return NULL;
    }

    //converting the object hash into hex decimal form
    for(int i = 0; i < SHA_DIGEST_LENGTH; ++i){
        snprintf(hash_hex + i * 2, 3, "%02x", raw_hash[i]);
    }
    hash_hex[40] = '\0';
    free(raw_hash);
    return hash_hex;

}
