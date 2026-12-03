#ifndef HASH_H
#define HASH_H
#include <stddef.h>
#define HASH_SIZE 40
void create_hash(const unsigned char *blob,size_t blobSize, char hashHex[], int hashHexSize);
int validate_hash(const char *hash);
#endif