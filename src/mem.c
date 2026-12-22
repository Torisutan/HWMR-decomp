#include <stdlib.h>
#include <string.h>
#include "mem.h"

// GLOBAL: HOTWHEELS 0x00476ac0
static MemHeap *memHeaps[MEM_HEAPS];

// FUNCTION: HOTWHEELS 0x00422fc0
int memHeapSetSize(int heap, int size)
{
    return 0;
}

// FUNCTION: HOTWHEELS 0x00422ff0
int memInit(void)
{
    int i;

    for (i = 0; i < MEM_HEAPS; i++)
        memHeaps[i] = 0;
    memHeapCreate("DEFAULT");
    return 1;
}

// FUNCTION: HOTWHEELS 0x00423020
int memHeapCreate(char *name)
{
    MemHeap *heap;
    int id;
    int i;

    for (id = 0; id < MEM_HEAPS; id++)
        if (!memHeaps[id])
            break;
    if (id == MEM_HEAPS)
        return -1;
    heap = malloc(sizeof(MemHeap));
    if (!heap)
        return -1;
    memHeaps[id] = heap;
    if (name) {
        for (i = 0; name[i] && i < MEM_NAME - 1; i++)
            heap->name[i] = name[i];
        heap->name[i] = 0;
    } else
        heap->name[0] = 0;
    for (i = 0; i < MEM_GROUPS; i++)
        heap->groups[i] = 0;
    return id;
}

// FUNCTION: HOTWHEELS 0x004230d0
void *memAlloc(int heap, int size)
{
    int i, j, k;
    MemHeap *h;
    MemGroup *group;
    MemPage *page;
    void *ptr;

    if (size <= 0)
        return 0;
    if (!memHeaps[heap])
        memHeaps[heap] = (MemHeap *)1234; /* so that using a missing heap faults */
    h = memHeaps[heap];
    for (i = 0; h->groups[i] && i < MEM_GROUPS; i++) {
        group = h->groups[i];
        for (j = 0; group->pages[j] && j < MEM_PAGES; j++) {
            page = group->pages[j];
            for (k = 0; page->blocks[k].size && k < MEM_BLOCKS; k++)
                ;
            if (k != MEM_BLOCKS) {
                ptr = malloc(size);
                if (!ptr)
                    return 0;
                page->blocks[k].ptr = ptr;
                page->blocks[k].size = size;
                return ptr;
            }
        }
        if (j != MEM_PAGES) {
            page = malloc(sizeof(MemPage));
            if (!page)
                return 0;
            group->pages[j] = page;
            for (k = 1; k < MEM_BLOCKS; k++)
                page->blocks[k].size = 0;
            ptr = malloc(size);
            if (!ptr)
                return 0;
            page->blocks[0].size = size;
            page->blocks[0].ptr = ptr;
            return ptr;
        }
    }
    if (i == MEM_GROUPS)
        return 0;
    group = malloc(sizeof(MemGroup));
    if (!group)
        return 0;
    h->groups[i] = group;
    for (j = 0; j < MEM_PAGES; j++)
        group->pages[j] = 0;
    page = malloc(sizeof(MemPage));
    if (!page)
        return 0;
    group->pages[0] = page;
    for (k = 0; k < MEM_BLOCKS; k++)
        page->blocks[k].size = 0;
    ptr = malloc(size);
    if (!ptr)
        return 0;
    page->blocks[0].size = size;
    page->blocks[0].ptr = ptr;
    return ptr;
}

// FUNCTION: HOTWHEELS 0x00423280
void *memAllocClear(int heap, int bytes)
{
    void *mem;

    mem = memAlloc(heap, bytes);
    if (mem) {
        __asm {
            pushf
            push edi
            cld
            mov edi, mem
            xor eax, eax
            mov ecx, bytes
            shr ecx, 2
            rep stosd
            mov ecx, bytes
            and ecx, 3
            rep stosb
            pop edi
            popf
        }
    }
    return mem;
}

// FUNCTION: HOTWHEELS 0x004232c0
int memFree(int heap, void *ptr)
{
    int i, j, k;
    MemHeap *h;
    MemGroup *group;
    MemPage *page;

    if (!ptr)
        return 0;
    h = memHeaps[heap];
    for (i = 0; i < MEM_GROUPS; i++) {
        group = h->groups[i];
        if (!group)
            continue;
        for (j = 0; j < MEM_PAGES; j++) {
            page = group->pages[j];
            if (!page)
                continue;
            for (k = 0; k < MEM_BLOCKS; k++) {
                if (page->blocks[k].ptr == ptr) {
                    free(ptr);
                    page->blocks[k].size = 0;
                    return 1;
                }
            }
        }
    }
    return 0;
}

// FUNCTION: HOTWHEELS 0x00423340
int memHeapDestroy(int heap)
{
    int i, j, k;
    MemHeap *h;
    MemGroup *group;
    MemPage *page;

    h = memHeaps[heap];
    for (i = 0; i < MEM_GROUPS; i++) {
        group = h->groups[i];
        if (group) {
            for (j = 0; j < MEM_PAGES; j++) {
                page = group->pages[j];
                if (page) {
                    for (k = 0; k < MEM_BLOCKS; k++) {
                        if (page->blocks[k].size)
                            free(page->blocks[k].ptr);
                    }
                    free(page);
                }
            }
            free(group);
        }
    }
    free(h);
    memHeaps[heap] = 0;
    return 1;
}

// FUNCTION: HOTWHEELS 0x00423410
int memExit(void)
{
    int i;

    for (i = 0; i < MEM_HEAPS; i++)
        if (memHeaps[i])
            memHeapDestroy(i);
    return 1;
}
