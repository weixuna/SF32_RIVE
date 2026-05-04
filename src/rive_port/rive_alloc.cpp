#include "rive_alloc.h"

#if defined(RIVE_THORVG_RTTHREAD)

#include "rtthread.h"

#include <stdint.h>

#ifndef RIVE_PSRAM_BASE
#define RIVE_PSRAM_BASE 0x60000000u
#endif

#ifndef RIVE_PSRAM_SIZE
#define RIVE_PSRAM_SIZE 0x00800000u
#endif

extern "C" {
extern char __RW_PSRAM_NON_RET_end__;
}

static struct rt_memheap s_rive_psram_heap;
static rt_bool_t s_rive_psram_heap_initialized = RT_FALSE;
static rt_bool_t s_rive_psram_heap_ready = RT_FALSE;

static uintptr_t rive_psram_start(void)
{
    uintptr_t start = (uintptr_t)&__RW_PSRAM_NON_RET_end__;
    uintptr_t end = (uintptr_t)RIVE_PSRAM_BASE + (uintptr_t)RIVE_PSRAM_SIZE;

    if (start < (uintptr_t)RIVE_PSRAM_BASE || start >= end)
    {
        start = (uintptr_t)RIVE_PSRAM_BASE;
    }

    return RT_ALIGN(start, RT_ALIGN_SIZE);
}

static void rive_psram_heap_init_once(void)
{
    uintptr_t start;
    uintptr_t end;

    if (s_rive_psram_heap_initialized)
    {
        return;
    }

    start = rive_psram_start();
    end = (uintptr_t)RIVE_PSRAM_BASE + (uintptr_t)RIVE_PSRAM_SIZE;

    if (end > start + 4096u)
    {
        rt_err_t err = rt_memheap_init(&s_rive_psram_heap,
                                       "rive_psram",
                                       (void*)start,
                                       (rt_size_t)(end - start));
        if (err == RT_EOK)
        {
            s_rive_psram_heap_ready = RT_TRUE;
            rt_kprintf("[rive] psram heap ready: start=0x%08x size=%u\n",
                       (unsigned int)start,
                       (unsigned int)(end - start));
        }
        else
        {
            rt_kprintf("[rive] psram heap init failed: start=0x%08x size=%u err=%d\n",
                       (unsigned int)start,
                       (unsigned int)(end - start),
                       (int)err);
        }
    }
    else
    {
        rt_kprintf("[rive] psram heap unavailable: start=0x%08x end=0x%08x\n",
                   (unsigned int)start,
                   (unsigned int)end);
    }

    s_rive_psram_heap_initialized = RT_TRUE;
}

extern "C" void* rive_alloc(size_t size)
{
    void* ptr;

    if (size == 0)
    {
        size = 1;
    }

    rive_psram_heap_init_once();

    ptr = RT_NULL;
    if (s_rive_psram_heap_ready)
    {
        ptr = rt_memheap_alloc(&s_rive_psram_heap, (rt_size_t)size);
    }
    if (!ptr)
    {
        ptr = rt_malloc((rt_size_t)size);
    }
    return ptr;
}

extern "C" void* rive_calloc(size_t count, size_t size)
{
    size_t total;
    void* ptr;

    if (count == 0 || size == 0)
    {
        count = 1;
        size = 1;
    }

    if (size != 0 && count > ((size_t)-1 / size))
    {
        return RT_NULL;
    }

    total = count * size;
    ptr = rive_alloc(total);
    if (ptr)
    {
        rt_memset(ptr, 0, total);
    }
    return ptr;
}

extern "C" void* rive_realloc(void* ptr, size_t size)
{
    if (!ptr)
    {
        return rive_alloc(size);
    }

    if (size == 0)
    {
        rive_free(ptr);
        return RT_NULL;
    }

    if (s_rive_psram_heap_ready && rive_ptr_is_psram(ptr))
    {
        return rt_memheap_realloc(&s_rive_psram_heap, ptr, (rt_size_t)size);
    }

    return rt_realloc(ptr, (rt_size_t)size);
}

extern "C" bool rive_ptr_is_psram(const void* ptr)
{
    uintptr_t addr = (uintptr_t)ptr;
    return addr >= (uintptr_t)RIVE_PSRAM_BASE &&
           addr < ((uintptr_t)RIVE_PSRAM_BASE + (uintptr_t)RIVE_PSRAM_SIZE);
}

extern "C" void rive_free(void* ptr)
{
    if (!ptr)
    {
        return;
    }

    if (s_rive_psram_heap_ready && rive_ptr_is_psram(ptr))
    {
        rt_memheap_free(ptr);
    }
    else
    {
        rt_free(ptr);
    }
}

#else

#include <stdlib.h>

extern "C" void* rive_alloc(size_t size)
{
    return malloc(size);
}

extern "C" void* rive_calloc(size_t count, size_t size)
{
    return calloc(count, size);
}

extern "C" void* rive_realloc(void* ptr, size_t size)
{
    return realloc(ptr, size);
}

extern "C" bool rive_ptr_is_psram(const void* ptr)
{
    (void)ptr;
    return false;
}

extern "C" void rive_free(void* ptr)
{
    free(ptr);
}

#endif
