#include "object.h"
#include "compression.h"
#include <sys/stat.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>

int is_directory_exists(const char *path) {
    struct stat stats;

    // stat() returns 0 if the path exists
    if (stat(path, &stats) == 0) {
        // Check if the existing path is a directory
        return S_ISDIR(stats.st_mode);
    }

    return 0; // Path does not exist
}

int file_exists(const char *path) {
    struct stat stats;

    // stat() returns 0 if the path exists
    if (stat(path, &stats) == 0) {
        // Check if the existing path is a file
        return S_ISREG(stats.st_mode);
    }

    return 0; // Path does not exist
}
unsigned char *create_object(const unsigned char *content, size_t contentSize, size_t *objectSize){
     
    if(content == NULL || objectSize == NULL){
       perror("empty fields");
       return NULL;
    }
    //creating the a buffer for header.
    //header contains
    // blob <constent_size>\0content
    char header[64];

    int headerlen = snprintf(header, sizeof(header),"blob %zu",contentSize);

    if(headerlen < 0 || headerlen >= sizeof(header)){
        perror("header lenght exceeds");
        return NULL;
    }
    
    //calculating the blob size.
    *objectSize = headerlen + contentSize + 1;
    //allocate buffer for blob.
    unsigned char *blob = malloc(*objectSize);
    //check if blob allocation fails.
    if(blob == NULL){
        perror("blob allocatin failed");
        return NULL;
    }
    //copy the contents of header.
    memcpy(blob,header,(size_t)headerlen);
    blob[headerlen] = '\0';
    //copy the contents of content buffer to blob buffer.
    memcpy(blob + headerlen +1 , content, contentSize);

    return blob;
}

int save_object(const unsigned char *object , size_t objectSize, char *hashHex){

    if(object == NULL || hashHex == NULL){
        perror("empty fields");
        return 0;
    }

       //blob compression.
        unsigned char *compressed = NULL;
        size_t compressedSize = 0;

        if(compress_blob(object,objectSize,&compressed, &compressedSize) == -1){
            free(compressed);
            return 0;
        }
        
        //creating a dirname of first two charecters of object hash which is 40 charecters.
        char dirname[30];
        int n = sprintf(dirname,".ngit/objects/%c%c",hashHex[0],hashHex[1]);
        dirname[n] = '\0';
        
        //check if the directory not exist then it creates the directory of that name.
        if(!is_directory_exists(dirname)){
            if(mkdir(dirname, 0777) != 0){
                perror("failed to initailize repository.");
	            return 0;
            }
        }
        //creating file name for object blob by giving the remaining 38 charecters of hash.
        char filename[55];
        n = sprintf(filename,"%s/%s",dirname, hashHex+2);
        filename[n] = '\0';
        
        if(file_exists(filename)){
            goto end;
        }
        //crating file for compressed blob object.
        int fd = open(filename, O_CREAT | O_WRONLY, 0777);
        //check if the file cretion failed.
        if(fd == -1){
          free(compressed);
          return 0;
        }
        
        // writing compressed in the file.
        if(write(fd , compressed , compressedSize) != compressedSize){
            perror("failed to write");
            close(fd);
            return 0;
        }
        
        close(fd);
        end:
        free(compressed);
        return 1;
}