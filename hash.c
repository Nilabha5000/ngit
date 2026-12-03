#include "hash.h"
#include <string.h>
#include <openssl/sha.h>
#include <stdio.h>

#define IS_HEX(c) ((c) >= 'a' && (c) <= 'f' || \
    (c) >= '0' && (c) <= '9' ||\
    (c) >= 'A' && (c) <= 'F')
void create_hash(const unsigned char *blob,size_t blobSize, char hashHex[], int hashHexSize){
     //buffer for hash.
    unsigned char hash[SHA_DIGEST_LENGTH];
    
    //calculating the hash using SHA 1 algorithm.
    SHA1(blob,blobSize,hash);

    //converting the object hash into hex decimal form
    for(int i = 0; i < SHA_DIGEST_LENGTH; ++i){
        snprintf(hashHex + i * 2, 3, "%02x", hash[i]);
    }
    hashHex[hashHexSize-1] = '\0';
}

int validate_hash(const char *hash){

    if(!hash) return 0;

    if(strlen(hash) != HASH_SIZE) return 0;
     
    for(int i = 0; i < HASH_SIZE; ++i){

        if(!IS_HEX(hash[i])) return 0;
    }

    return 1;

}