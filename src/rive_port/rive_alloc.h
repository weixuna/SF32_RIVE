#ifndef RIVE_ALLOC_H
#define RIVE_ALLOC_H

#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

void* rive_alloc(size_t size);
void* rive_calloc(size_t count, size_t size);
void* rive_realloc(void* ptr, size_t size);
void rive_free(void* ptr);
bool rive_ptr_is_psram(const void* ptr);

#ifdef __cplusplus
}
#endif

#endif
