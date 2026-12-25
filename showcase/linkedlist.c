#include "../linkedlist.h"
#define FCL_ARENA_IMPL
#include "../arena.h"

ARENA_GLOB_INIT(arena, KiB(1));

int main() {
  Allocator ar_alctr = ar_allocator(&arena);

  int arr[] = { 1, 2, 3 };

  puts("-> printing list of int:");
  Node* ll = ll_from_array(&ar_alctr, arr, 3);
  ll_printd(ll);

  Node* ll2 = ll_empty(NULL);
  ll_append(NULL, ll2, 1);
  ll_append(NULL, ll2, 1);
  ll_append(NULL, ll2, 1);
  ll_free(NULL, ll2);

  return 0;
}
