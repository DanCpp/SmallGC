#ifndef GC
#define GC

#include <stddef.h>

void gc_init(void* stack);

void* gc_malloc(size_t nmemb);
void* gc_calloc(size_t n, size_t memb);
void* gc_realloc(void* old, size_t nmemb);
void gc_collect();

void gc_deinit();

#endif 
