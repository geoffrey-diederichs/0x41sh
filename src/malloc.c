#include "malloc.h"
#include "syscall.h"
#include "string.h"

#define MIN_BLOCK 16
#define ALIGN 8
#define ALIGN_MASK (ALIGN - 1)

typedef struct block {
    size_t size;
    struct block *next;
} block_t;

static block_t *free_list;
static void *heap_end;

static size_t align_up(size_t n)
{
    return (n + ALIGN_MASK) & ~ALIGN_MASK;
}

static void *morecore(size_t n)
{
    if (!heap_end)
    {
        heap_end = sys_brk(NULL);
        if (heap_end == (void *)-1)
            return NULL;
    }
    void *prev = heap_end;
    void *new_end = (char *)heap_end + n;
    if (sys_brk(new_end) != new_end)
        return NULL;
    heap_end = new_end;
    return prev;
}

void *malloc(size_t size)
{
    if (size == 0)
        return NULL;
    size = align_up(size + sizeof(block_t));
    if (size < sizeof(block_t))
        size = sizeof(block_t);

    block_t **prev = &free_list;
    for (block_t *p = free_list; p; prev = &p->next, p = p->next)
    {
        if (p->size >= size)
        {
            *prev = p->next;
            if (p->size >= size + sizeof(block_t) + MIN_BLOCK)
            {
                block_t *rest = (block_t *)((char *)p + size);
                rest->size = p->size - size;
                rest->next = free_list;
                free_list = rest;
                p->size = size;
            }
            return (char *)p + sizeof(block_t);
        }
    }

    block_t *blk = (block_t *)morecore(size);
    if (!blk)
        return NULL;
    blk->size = size;
    return (char *)blk + sizeof(block_t);
}

void free(void *ptr)
{
    if (!ptr)
        return;
    block_t *blk = (block_t *)((char *)ptr - sizeof(block_t));
    blk->next = free_list;
    free_list = blk;
}

void *realloc(void *ptr, size_t size)
{
    if (!ptr)
        return malloc(size);
    if (size == 0)
    {
        free(ptr);
        return NULL;
    }
    block_t *blk = (block_t *)((char *)ptr - sizeof(block_t));
    size_t old_size = blk->size - sizeof(block_t);
    if (size <= old_size)
        return ptr;
    void *new_ptr = malloc(size);
    if (!new_ptr)
        return NULL;
    size_t copy = old_size < size ? old_size : size;
    for (size_t i = 0; i < copy; i++)
        ((char *)new_ptr)[i] = ((char *)ptr)[i];
    free(ptr);
    return new_ptr;
}
