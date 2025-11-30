#include "gc.h"
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>

void task() {
  char* ptr = gc_malloc(100);
  ptr[0] = 'A';
  ptr[1] = '\0';
}

int main(int argc, char** argv) {
  gc_init(&argc); 

  [[maybe_unused]] int a = 5;
  int* arr = gc_malloc(10 * sizeof(int)); 
  for (int i = 0; i < 10; i++) {
    arr[i] = i * 10;
  }
  size_t* p = gc_calloc(5, sizeof(size_t));
  for (int i = 0; i < 5; i++) {
    p[i] = i + 50;
  }
  p = gc_realloc(p, 10 * sizeof(size_t));
  p[5] = 200;

  printf("Before gc_collect: a=%p, arr=%p, p=%p\n", (void*)&a, (void*)&arr, (void*)&p);

  task();
  gc_collect();

  gc_deinit();
  return 0;
}