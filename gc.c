#include "gc.h"

#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include <setjmp.h>

#ifdef __x86_64__
#define REGISTERS_COUNT 14
#endif


typedef struct __ptr__{
  char* ptr;
  bool marked;
  struct __ptr__* next;
  size_t size;
} ptr_t;

typedef struct {
  ptr_t* pointers;
  size_t size;
  char* stack;
} ptr_collect_t;

static ptr_collect_t gcollector = {0};

static void
failed_message(const char* message) {
  fprintf(stderr, "%s", message);
}

static bool
add_pointer(void* ptr, size_t size) {
  ptr_t* new_ptr = malloc(sizeof(ptr_t));
  if (!new_ptr) {
    failed_message("add_pointer: allocation failed\n");
    return false;
  }

  new_ptr->ptr = ptr;
  new_ptr->marked = false;
  new_ptr->next = gcollector.pointers;
  gcollector.pointers = new_ptr;
  gcollector.size++;

  return true;
}

static ptr_t* 
find_metadata(char* user_ptr) {
  ptr_t* current = gcollector.pointers;
  while (current != NULL) {
    if (current->ptr == user_ptr) {
      return current;
    }
    current = current->next;
  }
  return NULL;
}

void gc_mark(char* user_ptr) {
  ptr_t* obj_meta = find_metadata(user_ptr);

  if (obj_meta == NULL || obj_meta->marked) {
    return; 
  }

  obj_meta->marked = true;

  for (size_t i = 0; i < obj_meta->size; i += sizeof(void*)) {
    char* potential_ptr = *(char**)(obj_meta->ptr + i);
    gc_mark(potential_ptr);
  }
}

static void
mark_pointers(char* stack_high_addr) {
  char stack_low_mark;
  char* stack_low_addr = (char*)&stack_low_mark;

  if (stack_low_addr >= stack_high_addr) {
      char* temp = stack_high_addr;
      stack_high_addr = stack_low_addr;
      stack_low_addr = temp;
  }

  size_t word_size = sizeof(void*);
  for (char* current_word_ptr = stack_high_addr;
       current_word_ptr >= stack_low_addr;
       current_word_ptr -= word_size)
  {
    void* potential_pointer = *(void**)current_word_ptr;

    if (potential_pointer) {
      ptr_t* meta = find_metadata((char*)potential_pointer);

      if (meta != NULL && !meta->marked) {
          gc_mark(meta->ptr);
      }
    }
    
    if (current_word_ptr == stack_low_addr) break;
  }
}

static void
sweep_pointers() {
  ptr_t* current = gcollector.pointers;
  ptr_t* prev = NULL;

  while (current) {
    if (!current->marked) {
      free(current->ptr);
      if (prev) {
        prev->next = current->next;
      } else {
        gcollector.pointers = current->next;
      }
      ptr_t* temp = current;
      current = current->next;
      free(temp);
      gcollector.size--;
    } else {
      current->marked = false;
      prev = current;
      current = current->next;
    }
  }
}

static void
mark_from_registers() {
  jmp_buf env;
  setjmp(env); 
  for (size_t i = 0; i < sizeof(env); i += sizeof(void*)) {
    void* potential_ptr = ((void**)env)[i];
    if (potential_ptr != NULL) {
        gc_mark((char*)potential_ptr);
    }
  }
}


void gc_collect() {
  mark_pointers(gcollector.stack);
  mark_from_registers();
  sweep_pointers();

  printf("Garbage collection complete. Remaining allocations: %zu\n", gcollector.size);
}


void gc_init(void* stack) {
  gcollector.size = 0;
  gcollector.stack = stack;
  gcollector.pointers = NULL;
}

void* gc_malloc(size_t nmemb) {
  char* ptr = malloc(nmemb);
  if (!ptr) {
    failed_message("gc_malloc: allocation failed\n");
    return NULL;
  }

  if (!add_pointer(ptr, nmemb)) {
    free(ptr);
    return NULL;
  }

  return ptr;
}

void* gc_calloc(size_t n, size_t memb) {
  char* ptr = calloc(n, memb);
  if (!ptr) {
    failed_message("gc_calloc: allocation failed\n");
    return NULL;
  }

  if (!add_pointer(ptr, n * memb)) {
    free(ptr);
    return NULL;
  }

  return ptr;
}


void* gc_realloc(void* old, size_t nmemb) {
  ptr_t* current = gcollector.pointers;
  while (current) {
    if (current->ptr == old) {
      char* new_ptr = realloc(old, nmemb);
      if (!new_ptr) {
        failed_message("gc_realloc: allocation failed\n");
        return NULL;
      }
      current->ptr = new_ptr;
      return new_ptr;
    }
    current = current->next;
  }

  failed_message("gc_realloc: pointer not found\n");
  return NULL;
}




void gc_deinit() {
  ptr_t* current = gcollector.pointers;
  while (current) {
    ptr_t* next = current->next;
    free(current->ptr);
    free(current);
    current = next;
  }
  gcollector.pointers = NULL;
  gcollector.size = 0;
}