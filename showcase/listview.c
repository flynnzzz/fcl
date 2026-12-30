#define FCL_LISTVIEW_IMPL
#include "../listview.h"
#define FCL_ARENA_IMPL
#include "../arena.h"

ARENA_GLOB_INIT(arena, KiB(1));

LISTVIEW_DEFINE(int, int);

int int_to_str(char* buf, size_t size, const int item) {
  return snprintf(buf, size, "%d", item);
}

int main() {
  int arr[] = { 1, 2, 3 };
  Allocator a = ar_allocator(&arena);

  puts("-> printing list of int:");
  Node_int* ll = lv_from_array_int(&a, arr, 3);
  lv_print_int(ll, int_to_str);

  puts("-> appending values:");
  lv_append_int(ll, -1);
  lv_append_int(ll, -2);
  lv_append_int(ll, -3);
  lv_print_int(ll, int_to_str);

  puts("-> iterating over list of int:");
  Node_int* curr;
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
    printf("%zu: %d\t", i, lv_get_int(ll, i));
  }
  puts("");

  puts("-> list to array:");
  int* array = lv_to_array_int(&a, ll);
  lv_iforeach(i, ll) {
    printf("%d ", array[i]);
  }
  puts("");

  return 0;
}
