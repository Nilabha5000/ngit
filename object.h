#ifndef OBJECT_H
#define OBJECT_H
#include <stddef.h>
unsigned char *create_object(const unsigned char *content,size_t contentSize, size_t *objectSize);
int save_object(const unsigned char *object , size_t objectSize , char *hashHex);
#endif