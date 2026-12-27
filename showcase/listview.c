#include "../listview.h"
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
  Node* ll = lv_from_array(&ar_alctr, arr, 3);
  lv_print(ll, int_to_str);

  puts("-> iterating over list of int:");
  Node* curr;
  lv_foreach(curr, ll) {
    printf("%d ", curr->contents);
  }
  puts("");

  puts("-> iterating over list of int in reverse:");
  lv_foreach_reverse(curr, ll) {
    printf("%d ", curr->contents);
  }
  puts("");

  puts("-> iterating over list of int with index:");
  size_t i;
  lv_iforeach(i, ll) {
    printf("%zu: %d\t", i, lv_get(ll, i));
  }
  puts("");

  puts("-> list to array:");
  T* array = lv_to_array(&ar_alctr, ll);
  lv_iforeach(i, ll) {
    printf("%d ", array[i]);
  }
  puts("");

  return 0;
}
