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

  int arr[] = { 1, 2, 3 };

  puts("-> printing list of int:");
  Node* ll = ll_from_array(&ar_alctr, arr, 3);
  ll_print(ll, int_to_str);

  puts("-> iterating over list of int:");
  Node* curr;
  ll_foreach(curr, ll) {
    printf("%d ", curr->contents);
  }
  puts("");

  puts("-> iterating over list of int with index:");
  size_t i;
  ll_iforeach(i, ll) {
    printf("%zu: %d\t", i, ll_get(ll, i));
  }
  puts("");

  Node* ll2 = ll_empty(NULL);
  ll_append(NULL, ll2, 1);
  ll_append(NULL, ll2, 1);
  ll_append(NULL, ll2, 1);
  ll_free(NULL, ll2);

  return 0;
}
