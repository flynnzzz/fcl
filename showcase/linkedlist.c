#include "../linkedlist.h"
#include <stdio.h>
#define FCL_ARENA_IMPL
#include "../arena.h"

ARENA_GLOB_INIT(arena, KiB(1));

int int_to_str(char* buf, size_t size, const int item) {
  return snprintf(buf, size, "%d", item);
}

int main() {
  Allocator ar_alctr = ar_allocator(&arena);

  T arr[] = { 1, 2, 3 };

  puts("-> printing list of int:");
  Node* ll = ll_from_array(&ar_alctr, arr, 3);
  ll_print(ll, int_to_str);

  puts("-> iterating over list of int:");
  Node* curr;
  ll_foreach(curr, ll) {
    printf("%d ", curr->contents);
  }
  puts("");

  puts("-> iterating over list of int in reverse:");
  ll_foreach_reverse(curr, ll) {
    printf("%d ", curr->contents);
  }
  puts("");

  puts("-> iterating over list of int with index:");
  size_t i;
  ll_iforeach(i, ll) {
    printf("%zu: %d\t", i, ll_get(ll, i));
  }
  puts("");

  puts("-> list to array:");
  T* array = ll_to_array(&ar_alctr, ll);
  ll_iforeach(i, ll) {
    printf("%d ", array[i]);
  }
  puts("");

  return 0;
}
