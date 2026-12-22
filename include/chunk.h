/* Reader for files made of nested chunks: size, id, data. Names are inferred.
   Declared without prototypes, like the original: the compiler did not inline them in modelLoad. */
#ifndef CHUNK_H
#define CHUNK_H

#include "libsn.h"

typedef struct Chunk {
    struct Chunk *parent;
    int id;
    int start;
    int size;       /* with the 8 bytes of size and id */
} Chunk;

extern Chunk *chunk;
extern FILE *chunkFile;

int chunkOpen();
int chunkMore();
int chunkRead();        /* void *buffer */
int chunkSkip();
int chunkClose();

#endif
