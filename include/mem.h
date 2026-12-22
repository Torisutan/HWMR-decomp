#ifndef MEM_H
#define MEM_H

#ifdef __cplusplus
extern "C" {
#endif

#define MEM_HEAPS 256  /* heaps */
#define MEM_GROUPS 64  /* groups in a heap */
#define MEM_PAGES 64   /* pages in a group */
#define MEM_BLOCKS 16  /* blocks in a page */
#define MEM_NAME 64

typedef struct {
    void *ptr;
    int size;          /* 0 = free slot */
} MemBlock;

typedef struct {
    MemBlock blocks[MEM_BLOCKS];
} MemPage;

typedef struct {
    MemPage *pages[MEM_PAGES];
} MemGroup;

typedef struct {
    char name[MEM_NAME];
    MemGroup *groups[MEM_GROUPS];
} MemHeap;

int memInit(void);
int memHeapCreate(char *name);
int memHeapSetSize(int heap, int size); /* does nothing on PC */
void *memAlloc(int heap, int size);
void *memAllocClear(int heap, int bytes); /* zero-filled */
int memFree(int heap, void *ptr);
int memHeapDestroy(int heap);
int memExit(void);

#ifdef __cplusplus
}
#endif

#endif
