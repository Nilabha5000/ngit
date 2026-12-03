#ifndef COMPRESSION_H
#define COMPRESSION_H

#include <stddef.h>
int compress_blob(const unsigned char *input, size_t input_len , unsigned char **output , size_t *output_len);
int decompress_blob(const unsigned char *input, size_t input_len , unsigned char **output , size_t *output_len);

#endif