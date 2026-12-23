#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <openssl/sha.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include "compression.h"
#include "object.h"
#include "obj_map.h"
#include "hash.h"
#include "index.h"
#include "obj_list.h"
#include "tree.h"
int init(){
     //for getting the current working directory
     char cwd[1024] = {0};

    if(getcwd(cwd, sizeof(cwd)) == NULL){

        perror("getcwd");
        return 1;
     }

     //create .ngit directory

    if(mkdir(".ngit", 0777) != 0){
	  if(errno == EEXIST){
         fprintf(stderr, "ngit: repository already exists\n");
      }
      else{
          perror("failed to initailize repository.");
      }
	  return 1;
    }
    //create .ngit/objects
    if(mkdir(".ngit/objects" , 0777) != 0){
	     perror("failed to initailize repository.");
	     return 1;
    }
    //create .ngit/refs
    if(mkdir(".ngit/refs" , 0777) != 0){
	     perror("failed to initailize repository.");
	     return 1;
    }
    //create .ngit/refs/heads
    if(mkdir(".ngit/refs/heads" , 0777) != 0){
	     perror("failed to initailize repository.");
	     return 1;
    }
    
    int fd = open(".ngit/HEAD", O_WRONLY | O_CREAT | O_EXCL, 0644);

    if(fd == -1){
        perror("failed to initaize the reopsitory");
        return 1;
    }
    
    const char *headContent = "ref: refs/heads/main";
    
    size_t len = strlen(headContent);
    ssize_t written = write(fd, headContent, len);

     if (written != (ssize_t)len) {
         perror("write HEAD");
         close(fd);
         return 1;
    }

    
    close(fd);

    fd = open(".ngit/config", O_WRONLY | O_CREAT | O_EXCL, 0644);

    if(fd == -1){
        perror("failed to initaize the reopsitory");
        return 1;
    }
    close(fd);

    printf("Initialized empty Ngit repository in %s/.ngit\n", cwd);

    return 0;

     

}

int directory_exists(const char *path) {
    struct stat stats;

    // stat() returns 0 if the path exists
    if (stat(path, &stats) == 0) {
        // Check if the existing path is a directory
        return S_ISDIR(stats.st_mode);
    }

    return 0; // Path does not exist
}
void hash_Obj(const char *filename , const char *mode){

    if(filename == NULL) return;
    
    //open the file.
    int fd = open(filename, O_RDONLY);
   
    if(fd == -1){
         
        fprintf(stderr,"fatal: could not open \'%s\' for reading: No such file or directory\n", filename);
        return;
    }
    //calculating the size of file contents.
    off_t size = lseek(fd, 0, SEEK_END);

    if (size == (off_t)-1) {
        perror("lseek");
        close(fd);
        return ;
    }

    if (lseek(fd, 0, SEEK_SET) == (off_t)-1) {  // Return to beginning
       perror("lseek");
       close(fd);
       return;
    }
    //allocating the buffer for content.
    unsigned char *content = malloc(size);

    if(content == NULL){
        perror("content buffer allocation failed");
        return;
    }
    //read the contents of file.
    if(read(fd , content, (size_t)size) < 0){
        perror("read failed");
        close(fd);
        free(content);
        return;
    }
    close(fd);
    size_t blobsize = 0;
    unsigned char *blob = create_object(content,(size_t)size, &blobsize);
    if(blob == NULL){
        free(content);
        return;
    }

    char hashHex[SHA_DIGEST_LENGTH*2 +1];
    create_hash(blob, blobsize, hashHex, SHA_DIGEST_LENGTH *2 +1);
    if(mode != NULL && strcmp(mode , "-w") == 0){
        //checking if .ngit exists or not.
        if(!directory_exists(".ngit/objects")){
            fprintf(stderr, "fatal: not a ngit repository\n");
            goto deallocate;
        }
       save_object(blob, blobsize, hashHex);
    }
    printf("%s\n",hashHex);
    //deallocating the remaining remaining resourses.
    deallocate:
    free(content);
    free(blob);
}

void cat_file(const char *objHash , const char *type){
    if(objHash == NULL || strlen(objHash) < 40 || type == NULL){
        fprintf(stderr, "fatal: only two arguments allowed in <type> <object> mode, not 1\n");
        return;
    }
    if(!directory_exists(".ngit")){
            fprintf(stderr, "fatal: not a ngit repository\n");
            return;
    }
    
    char objpath[60];
    
    int n1 = sprintf(objpath, ".ngit/objects/%c%c/%s", objHash[0], objHash[1], objHash+2);
    objpath[n1] = '\0';
    int fd = open(objpath, O_RDONLY);
    
    if(fd == -1){
       fprintf(stderr, "fatal: Not a valid object name %s\n",objHash);
       return;
    }
    
    off_t compressedSize = lseek(fd ,0 , SEEK_END);
    
    if(compressedSize == (off_t)-1){
        perror("lseek");
        close(fd);
        return;
    }
    if(lseek(fd , 0, SEEK_SET) == (off_t)-1){
        perror("lseek");
        close(fd);
        return;
    }

    unsigned char *compressed = malloc((size_t)compressedSize);
    
    if(compressed == NULL){
        perror("allocation failed for compressed buffer");
        close(fd);
        return;
    }
    if(read(fd, compressed, (size_t)compressedSize) < 0){
        perror("read failed");
        close(fd);
        free(compressed);
        return;
    }
    unsigned char *decompressed = NULL;
    size_t decompressSize = 0;

    if(decompress_blob(compressed, (size_t)compressedSize, &decompressed, &decompressSize) == -1){
        fprintf(stderr,"decompression failed\n");
        close(fd);
        return;
    }
    close(fd);
    /* Find the header separator. */
     unsigned char *separator = memchr(
         decompressed,
         '\0',
         decompressSize
    );

    if (!separator) {
       fprintf(stderr, "Invalid NGit object header\n");
        free(decompressed);
        free(compressed);
        return;
    }   

    size_t header_len = (size_t)(separator - decompressed);

    /* This example handles blob objects only. */
    if (header_len < 6 || memcmp(decompressed, "blob ", 5) != 0 
    && memcmp(decompressed, "tree ", 5) != 0)
    {
         fprintf(stderr, "Not a valid object\n");
         goto deallocate_resourses;
    }
    int type_size = 0;


    if(memcmp(decompressed, "blob ", 5) == 0){
        type_size = 5;
    } 
    else if(memcmp(decompressed, "tree " , 5) == 0) {
        type_size = 5;
    }

    else if(memcmp(decompressed, "commit " , 7) == 0) {
        type_size = 7;
    }

     /* Parse the content length after object ". */
    char size_text[32];
    size_t digits = header_len - type_size;

    if (digits == 0 || digits >= sizeof(size_text)) {
        fprintf(stderr, "Invalid object size\n");
        goto deallocate_resourses;
    }

    memcpy(size_text, decompressed + type_size, digits);
    size_text[digits] = '\0';

   char *end;
   unsigned long long parsed_size =
    strtoull(size_text, &end, 10);

    if (*end != '\0' || end == size_text ||
    parsed_size > SIZE_MAX) {
        fprintf(stderr, "Invalid object size\n");
        goto deallocate_resourses;
    }

   size_t object_size = (size_t)parsed_size;
   size_t header_and_separator = header_len + 1;

   if (object_size != decompressSize - header_and_separator) {
        fprintf(stderr, "Object size does not match object data\n");
        goto deallocate_resourses;
    }   
    
   
    if(strcmp(type , "-p") == 0){
        /* Output binary-safe content, without the NGit header. */

        if(memcmp(decompressed, "blob", 4) == 0)
            fwrite(separator + 1,1,object_size,stdout);
        else if(memcmp(decompressed , "tree", 4) == 0){

            char mode[7] = {0};
            unsigned char raw_hash[20] = {0};
            char hash_hex[41] = {0};

            char *basename = NULL;
            
            size_t tree_data_size = object_size - ((separator + 1) - decompressed);
             
            size_t i = 0;

            unsigned char *tree_data = separator +1;
            
            while(i < tree_data_size){
                size_t mode_size = 0, basename_size = 0;
                size_t mode_initial = i;
                while(i < tree_data_size && tree_data[i] != ' '){
                    mode_size++;
                    i++;
                }
                
                memcpy(mode, tree_data+ mode_initial, mode_size);
                mode[mode_size] = '\0';
                i++;
                size_t basename_initail = i;
                while(i < tree_data_size  && tree_data[i] != '\0'){
                    basename_size++;
                    i++;
                }

                basename = malloc(basename_size);
            
                memcpy(basename,  tree_data+basename_initail, basename_size);
                i++;
                basename[basename_size] = '\0';
                memcpy(raw_hash, tree_data+i, 20);

                //converting the object hash into hex decimal form
                for(int i = 0; i < SHA_DIGEST_LENGTH; ++i){
                   snprintf(hash_hex + i * 2, 3, "%02x", raw_hash[i]);
                }
                hash_hex[40] = '\0';
                
                if(strcmp(mode, "100644") == 0)
                  printf("%s blob %s\t%s\n",mode , hash_hex, basename);
                else if(strcmp(mode, "40000") == 0)
                  printf("%s tree %s\t%s\n",mode , hash_hex, basename);
                free(basename);
                i += 20;


            }
        }
    }
    else if(strcmp(type , "-s") == 0){
        printf("%lu\n",object_size);
    }
    else if(strcmp(type , "-t") == 0){
        fwrite(decompressed, 1, type_size-1, stdout);
        printf("\n");
    }
    else{
        fprintf(stderr,"error: unknown switch `%s\'\n",type);
    }

    deallocate_resourses:
    free(compressed);
    free(decompressed);
}

int add_file(const char *path, IndexTable *idxtbl){

    if(!path || !idxtbl){
       fprintf(stderr, "empty field\n");
       return 0;
    }
    int fd = open(path, O_RDONLY);
    if(fd == -1){
        
        fprintf(stderr,"fatal: could not open \'%s\' for reading: No such file or directory\n", path);
        return 0;
    }
    //calculating the size of file contents.
    off_t size = lseek(fd, 0, SEEK_END);

    if (size == (off_t)-1) {
        perror("lseek");
        close(fd);
        return 0;
    }

    if (lseek(fd, 0, SEEK_SET) == (off_t)-1) {  // Return to beginning
       perror("lseek");
       close(fd);
       return 0;
    }
    //allocating the buffer for content.
    unsigned char *content = malloc(size);

    if(content == NULL){
        perror("content buffer allocation failed");
        close(fd);
        return 0;
    }
    //read the contents of file.
    if(read(fd , content, (size_t)size) < 0){
        perror("read failed");
        close(fd);
        free(content);
        return 0;
    }
    close(fd);
    
    size_t blobSize = 0;
    unsigned char *blob = create_object(content,(size_t)size, &blobSize);
    
    if(blob == NULL){
        free(content);
        return 0;
    }
    free(content);
    char hashHex[HASH_SIZE+1];

    create_hash(blob,blobSize,hashHex, HASH_SIZE+1);
    if(save_object(blob, blobSize, hashHex) == 0){
        free(blob);
        return 0;
    }

    struct stat fileStat;

    if(stat(path, &fileStat) < 0){
        perror("stat error");
        free(blob);
        return 0;
    }

    unsigned int mode = (fileStat.st_mode & S_IXUSR)
                    ? 0100755
                    : 0100644;

    IndexEntry *idxentry = (IndexEntry*)get_obj(idxtbl->entries, path);
    if(idxentry != NULL){

        if(strcmp(idxentry->hash , hashHex) != 0){
        
            update_index(idxtbl, path , hashHex);
        }
    }
    else{
        add_index(idxtbl, mode , hashHex , path);
    }

    free(blob);

    return 1;
   
}
int add_all(const char *path , IndexTable *idxtbl){
     
    if(path == NULL || idxtbl == NULL)
      return 0;
    
    
    DIR *dir = opendir(path);
    
    if(dir == NULL){
        perror("can not access file or directory");
        return 0;
    }
    struct dirent *entry;

    while((entry = readdir(dir)) != NULL){
        if((strcmp(path, ".") == 0 && strcmp(entry->d_name, ".ngit") == 0) || strcmp(entry->d_name , ".") == 0 || strcmp(entry->d_name,"..") == 0) continue;

        char *newpath = malloc(strlen(path) + strlen(entry->d_name) +3);
        
            if(newpath == NULL){
               closedir(dir);
               perror("malloc");
               return 0;
            }
        int n = 0;
            
        if(entry->d_type == DT_DIR){
            n = sprintf(newpath,"%s/%s",path,entry->d_name);
            newpath[n] = '\0';

            if(add_all(newpath,idxtbl) == 0){
                closedir(dir);
                free(newpath);
                return 0;
            }
            free(newpath);
        }
        else if(entry->d_type == DT_REG){
            if(strcmp(path, ".") == 0)
               n = sprintf(newpath,"%s",entry->d_name);
            else
               n = sprintf(newpath,"%s/%s",path,entry->d_name);
            newpath[n] = '\0';
            if(add_file(newpath,idxtbl) == 0){
              closedir(dir);
              free(newpath);
              return 0;
            }

            free(newpath);
        }

    }

    closedir(dir);

    return 1;

}
void add(const char *path){
    
    if(!directory_exists(".ngit")){
        fprintf(stderr, "fatal: not a ngit repository\n");
        return;
    }

    if(path == NULL){
        fprintf(stderr , "Nothing specified, nothing added\n");
        return;
    }

    if(init_index() == 0){
        fprintf(stderr , "index initialization failed\n");
        return;
    }
    IndexTable idxtbl;
    idxtbl.entries = NULL;

    if(load_indexes(&idxtbl) == 0){
        return;
    }
    
    if(strcmp(path , ".") == 0){
        printf("inside .\n");
        add_all(path, &idxtbl);
    }
    else{
       if(add_file(path , &idxtbl) == 0){
          goto end;
       }
    }
    end:
    write_index(&idxtbl);
    free_entries(&idxtbl);
    destroy_obj_table(idxtbl.entries);


}

int is_modified(const char *path , const char *sha){
    if(!path || !sha) return -1;
    int fd = open(path, O_RDONLY);
    if(fd == -1){
        
        fprintf(stderr,"fatal: could not open \'%s\' for reading: No such file or directory\n", path);
        return -1;
    }
    //calculating the size of file contents.
    off_t size = lseek(fd, 0, SEEK_END);

    if (size == (off_t)-1) {
        perror("lseek");
        close(fd);
        return -1;
    }

    if (lseek(fd, 0, SEEK_SET) == (off_t)-1) {  // Return to beginning
       perror("lseek");
       close(fd);
       return -1;
    }
    //allocating the buffer for content.
    unsigned char *content = malloc(size);

    if(content == NULL){
        perror("content buffer allocation failed");
        close(fd);
        return -1;
    }
    //read the contents of file.
    if(read(fd , content, (size_t)size) < 0){
        perror("read failed");
        close(fd);
        free(content);
        return -1;
    }
    close(fd);
    
    size_t blobSize = 0;
    unsigned char *blob = create_object(content,(size_t)size, &blobSize);
    
    if(blob == NULL){
        free(content);
        return -1;
    }
    free(content);
    char hashHex[HASH_SIZE+1];

    create_hash(blob,blobSize,hashHex, HASH_SIZE+1);

    if(!validate_hash(hashHex)){
        fprintf(stderr, "fatel: not a valid generated hash\n");
        free(blob);
        return -1;
    }
    if(!validate_hash(sha)){
        fprintf(stderr, "fatel: not a valid hash\n");
        free(blob);
        return -1;
    }
 
    free(blob);
    if(strcmp(hashHex,sha) != 0){
        return 1;
    }

    return 0;
}

void free_filename(void *filename){
    free(filename);
}
int status_helper(const char *path , IndexTable *idxtbl , ObjList *untracked , ObjList *modified){
    if(!path || !idxtbl || !untracked || !modified) return 0;

    DIR *dir = opendir(path);
    if(dir == NULL){
        perror("opendir failed");
        return 0;
    }

    struct dirent *entry;

    while((entry = readdir(dir)) != NULL){
        if((strcmp(path, ".") == 0 && strcmp(entry->d_name, ".ngit") == 0) || strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name,"..") == 0) continue;

        char *newpath = malloc(strlen(path) + strlen(entry->d_name) +3);
        
            if(newpath == NULL){
               closedir(dir);
               perror("malloc");
               return 0;
            }
        int n = 0;
            
        if(entry->d_type == DT_DIR){
            n = sprintf(newpath,"%s/%s",path,entry->d_name);
            newpath[n] = '\0';

            if(status_helper(newpath,idxtbl,untracked, modified) == 0){
                closedir(dir);
                free(newpath);
                return 0;
            }
            free(newpath);
        }
        else if(entry->d_type == DT_REG){
            if(strcmp(path, ".") == 0)
               n = sprintf(newpath,"%s",entry->d_name);
            else
               n = sprintf(newpath,"%s/%s",path,entry->d_name);
            newpath[n] = '\0';

            
            if(!exists(idxtbl->entries,newpath)){
                if(objlist_append(untracked, strdup(newpath)) == 0){
                    fprintf(stderr, "filelist append failed\n"); 
                    closedir(dir);
                    free(newpath);
                    return 0;
                }
            }
            else{
                IndexEntry *idxentry = (IndexEntry*)get_obj(idxtbl->entries, newpath);

                if(idxentry == NULL){
                   closedir(dir);
                   free(newpath);
                   return 0;
                }
                idxentry->seen = 1;
                int flag = is_modified(newpath, idxentry->hash);

                if(flag == -1){
                    fprintf(stderr, "error in is_modified\n");
                    closedir(dir);
                    free(newpath);
                    return 0;
                }

                if(flag){

                    if(objlist_append(modified, strdup(newpath)) == 0){
                        fprintf(stderr, "filelist append failed\n"); 
                        closedir(dir);
                        free(newpath);
                        return 0;
                    }
                }
            }

            free(newpath);
        }

    }

    closedir(dir);
    return 1;
}
void status(){
    
    if(!directory_exists(".ngit")){
        fprintf(stderr, "fatal: not a ngit repository\n");
        return;
    }
    IndexTable idxtbl;
    idxtbl.entries = NULL;

    if(load_indexes(&idxtbl) == 0){
        return;
    }

    ObjList untracked = {0};
    ObjList modified = {0};
    if(objlist_init(&untracked, free_filename) == 0){
        perror("FileList initialzation failed");
        goto deallocate_resources;
    }
    
    if(objlist_init(&modified, free_filename) == 0){
        perror("FileList initialization failed");
        goto deallocate_resources;
    }
    
    
    if(status_helper(".", &idxtbl, &untracked, &modified) == 0){
        goto deallocate_file_name_list;
    }

    if(!empty(idxtbl.entries)){
        printf("Tracked files\n");
        for(struct bucket_list *i = idxtbl.entries->begin; i != NULL; i = i->next){

        for(struct bucket *j = i->start; j != NULL; j = j->next){

            IndexEntry *idxentry = (IndexEntry *)j->value;
            
            printf("\t\033[32m%s\033[0m\n",idxentry->path);
        }
      }
      printf("\n");
    }
   
    if(modified.size != 0){
        
        for(int i = 0; i < modified.size; ++i){
            printf("\t\033[31mmodified:  %s\033[0m\n",(char *)objlist_get(&modified, (size_t)i));
        }

        printf("\n");
    }
    
    if(!empty(idxtbl.entries)){
        for(struct bucket_list *i = idxtbl.entries->begin; i != NULL; i = i->next){

        for(struct bucket *j = i->start; j != NULL; j = j->next){

            IndexEntry *idxentry = (IndexEntry *)j->value;
            
            if(!idxentry->seen){
                printf("\t\033[31mdeleted:  %s\033[0m\n",idxentry->path);
            }
            
        }
      }
      printf("\n");
    }

    if(untracked.size != 0){
       printf("Untracked files\n");
        for(int i = 0; i < untracked.size; ++i){
            printf("\t\033[31m%s\033[0m\n",(char*)objlist_get(&untracked, (size_t)i));
        }
        printf("\n");
    }

    
    deallocate_file_name_list:
    objlist_free(&untracked);
    objlist_free(&modified);
    deallocate_resources:
    free_entries(&idxtbl);
    destroy_obj_table(idxtbl.entries);

}
int main(int argc , char *argv[]){

    if(argc < 2){
        fprintf(stderr , "ngit: ngit <command>\n");
        return 1;
    }

    if(strcmp(argv[1], "init") == 0)
      init();
    else if(strcmp(argv[1], "hash-object") == 0){
        hash_Obj(argv[2],argv[3]);
    }
    else if(strcmp(argv[1], "cat-file") == 0){
        cat_file(argv[2], argv[3]);
    }
    else if(strcmp(argv[1] , "add") == 0){
       
        size_t size = 0;
        for(int i = 2; i < argc; ++i){
            if(i == argc-1){
                size += snprintf(NULL,0,"%s",argv[i]);
            }
            else size += snprintf(NULL,0,"%s ",argv[i]);
        }

        char *path = malloc(size+1);
        if(path == NULL){
            perror("failed to allocate path");
            return 1;
        }
        size_t size1 = 0;
        for(int i = 2; i < argc; ++i){
            if(i == argc-1){
                size1 += sprintf(path+size1,"%s",argv[i]);
            }
            else size1 += sprintf(path+size1,"%s ",argv[i]);
        }
        
        path[size] = '\0';
        add(path);
        free(path);
    
    }
    else if(strcmp(argv[1], "status") == 0){
        status();
    }
    else if(strcmp(argv[1], "write-tree") == 0){
        char *sha = build_tree(".");

        if(sha){
            printf("%s\n",sha);
            free(sha);
        }
    }
    else
      fprintf(stderr , "ngit: \'%s\' is not a ngit command\n", argv[1]);
    return 0;
}
