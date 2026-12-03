#include "compression.h"
#include <zlib.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>

int compress_blob(
    const unsigned char *input,
    size_t input_len,
    unsigned char **output,
    size_t *output_len
) {
    if (!input || !output || !output_len)
        return -1;

    *output = NULL;
    *output_len = 0;

    if (input_len > ULONG_MAX)
        return -1;

    uLong bound = compressBound((uLong)input_len);

    if ((uintmax_t)bound > (uintmax_t)SIZE_MAX)
        return -1;

    unsigned char *buffer = malloc((size_t)bound);

    if (!buffer) {
        perror("malloc");
        return -1;
    }

    uLongf compressed_len = bound;

    int ret = compress2(
        buffer,
        &compressed_len,
        input,
        (uLong)input_len,
        Z_DEFAULT_COMPRESSION
    );

    if (ret != Z_OK) {
        fprintf(stderr, "Compression failed: %d\n", ret);
        free(buffer);
        return -1;
    }

    *output = buffer;
    *output_len = (size_t)compressed_len;

    return 0;
}

int decompress_blob(
    const unsigned char *input,
    size_t input_len,
    unsigned char **output,
    size_t *output_len
) {
    if (!input || !output || !output_len)
        return -1;

    *output = NULL;
    *output_len = 0;

    /* This implementation accepts compressed input up to UINT_MAX. */
    if (input_len > UINT_MAX)
        return -1;

    z_stream strm = {0};

    if (inflateInit(&strm) != Z_OK)
        return -1;

    size_t capacity = 4096;
    unsigned char *buffer = malloc(capacity);

    if (!buffer) {
        inflateEnd(&strm);
        return -1;
    }

    strm.next_in = (Bytef *)input;
    strm.avail_in = (uInt)input_len;

    int ret;

    for (;;) {
        size_t used = (size_t)strm.total_out;

        /* Grow the output buffer when it becomes full. */
        if (used == capacity) {
            if (capacity > SIZE_MAX / 2) {
                free(buffer);
                inflateEnd(&strm);
                return -1;
            }

            size_t new_capacity = capacity * 2;
            unsigned char *tmp =
                realloc(buffer, new_capacity);

            if (!tmp) {
                free(buffer);
                inflateEnd(&strm);
                return -1;
            }

            buffer = tmp;
            capacity = new_capacity;
        }

        used = (size_t)strm.total_out;

        strm.next_out = buffer + used;

        size_t available = capacity - used;

        strm.avail_out = (uInt)(
            available > UINT_MAX ? UINT_MAX : available
        );

        ret = inflate(&strm, Z_NO_FLUSH);

        if (ret == Z_STREAM_END)
            break;

        if (ret != Z_OK) {
            fprintf(stderr, "Decompression failed: %d\n", ret);
            free(buffer);
            inflateEnd(&strm);
            return -1;
        }
    }

    *output = buffer;
    *output_len = (size_t)strm.total_out;

    inflateEnd(&strm);
    return 0;
}

