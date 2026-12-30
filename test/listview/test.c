#define FCL_ARENA_IMPL
#include "../../test.h"
#include "../../arena.h"
#define FCL_LISTVIEW_IMPL
#include "../../listview.h"

ARENA_GLOB_INIT(glob_arena, MiB(10));

LISTVIEW_DEFINE(int, int);

int int_to_str(char* buf, size_t size, const int item) {
  return snprintf(buf, size, "%d", item);
}

testcase(
    empty_list,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* empty = lv_empty_int(&a);
    assert(lv_length(empty) == 0);
)

testcase(
    append,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    assert(lv_length(n) == 0);

    for (int i = 0; i < 100; i++) {
      lv_append_int(n, i);
    }
    for (int i = 0; i < 100; i++) {
      assert(lv_get_int(n, i) == i);
    }

    assert(lv_length(n) == 100);
)

testcase(
    getters,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);

    for (int i = 0; i < 100; i++) {
      lv_append_int(n, i);
    }
    assert(lv_length(n) == 100);

    assert(lv_getl_int(n) == 99);
    assert(lv_getf_int(n) == 0);
    assert(lv_get_int(n, 50) == 50);
)

testcase(
    default_allocator,
    Node_int* n = lv_empty_int(NULL);

    for (int i = 0; i < 100; i++) {
      lv_append_int(n, i);
    }
    assert(lv_length(n) == 100);

    assert(lv_getl_int(n) == 99);
    assert(lv_getf_int(n) == 0);
    assert(lv_get_int(n, 50) == 50);

    lv_free_int(n);
)

testcase(
    large_list,
    Node_int* n = lv_empty_int(NULL);

    for (int i = 0; i < 1000; i++) {
      lv_append_int(n, i);
    }
    assert(lv_length(n) == 1000);

    assert(lv_getl_int(n) == 999);
    assert(lv_getf_int(n) == 0);
    assert(lv_get_int(n, 500) == 500);

    lv_free_int(n);
)

testcase(
    insert,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);

    for (int i = 0; i < 100; i++) {
      lv_append_int(n, i);
    }

    // insert in the middle
    assert(lv_insert_int(n, 50, 50));
    assert(lv_get_int(n, 50) == 50);
    assert(lv_get_int(n, 51) == 50);
    assert(lv_length(n) == 101);

    // insert at the end
    assert(lv_insert_int(n, 101, 101));
    assert(lv_get_int(n, 101) == 101);
    assert(lv_length(n) == 102);

    // insert at the start
    assert(lv_insert_int(n, 0, 0));
    assert(lv_get_int(n, 0) == 0);
    assert(lv_length(n) == 103);
)

testcase(
    remove,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);

    for (int i = 0; i < 100; i++) {
      lv_append_int(n, i);
    }

    // remove 0: 0
    lv_rm_int(n, 0);
    assert(lv_get_int(n, 0) == 1);
    assert(lv_length(n) == 99);

    // remove 0: 1
    lv_rm_int(n, 0);
    assert(lv_get_int(n, 0) == 2);
    assert(lv_length(n) == 98);

    // remove 97: 99
    lv_rm_int(n, 97);
    assert(lv_get_int(n, 96) == 98);
    assert(lv_length(n) == 97);
)

testcase(
    from_array,
    int arr[] = { 1, 2, 3, 4, 5 };
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_from_array_int(&a, arr, 5);

    assert(n != NULL);
    assert(lv_length(n) == 5);
    assert(lv_get_int(n, 0) == 1);
    assert(lv_get_int(n, 4) == 5);
)

testcase(
    to_array,
    int arr[] = { 7, 8, 9 };
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_from_array_int(&a, arr, 3);

    int* out = lv_to_array_int(&a, n);
    assert(out != NULL);
    assert(out[0] == 7);
    assert(out[1] == 8);
    assert(out[2] == 9);
)

testcase(
    print,
    int arr[] = { 1, 2, 3 };
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_from_array_int(&a, arr, 3);

    assert(lv_print_int(n, int_to_str) == LV_OK);
    assert(lv_print_int(n, NULL) == LV_OK);
)

testcase(
    iteration,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);

    for (int i = 0; i < 10; i++) {
      lv_append_int(n, i);
    }

    int sum = 0;
    Node_int* curr;
    lv_foreach(curr, n) {
      sum += curr->contents;
    }
    assert(sum == 45);

    int count = 0;
    lv_foreach_reverse(curr, n) {
      assert(curr->contents == 9 - count);
      count++;
    }
    assert(count == 10);

    size_t i;
    lv_iforeach(i, n) {
      assert(lv_get_int(n, i) == (int)i);
    }
)

testcase(
    empty_getters,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);

    assert(lv_getl_int(n) == 0);
    assert(lv_getf_int(n) == 0);
    assert(lv_get_int(n, 0) == 0);
)

testcase(
    out_of_bounds,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);

    for (int i = 0; i < 5; i++) {
      lv_append_int(n, i);
    }

    assert(lv_get_int(n, 5) == 0);
    assert(lv_get_int(n, 100) == 0);
    assert(lv_rm_int(n, 5) == 0);
    assert(lv_insert_int(n, 6, 42) == LV_FAIL);
    assert(lv_length(n) == 5);
)

testcase(
    null_guards,
    assert(lv_length(NULL) == LV_SIZEFAIL);
    assert(lv_get_int(NULL, 0) == 0);
    assert(lv_getl_int(NULL) == 0);
    assert(lv_getf_int(NULL) == 0);
    assert(lv_append_int(NULL, 1) == NULL);
    assert(lv_insert_int(NULL, 0, 1) == LV_FAIL);
    assert(lv_rm_int(NULL, 0) == 0);
    assert(lv_free_int(NULL) == LV_FAIL);
    assert(lv_print_int(NULL, NULL) == LV_FAIL);
    assert(lv_from_array_int(NULL, NULL, 3) == NULL);
    assert(lv_to_array_int(NULL, NULL) == NULL);
)

testcase(
    single_item,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);

    lv_append_int(n, 42);
    assert(lv_length(n) == 1);
    assert(lv_getf_int(n) == 42);
    assert(lv_getl_int(n) == 42);
    assert(lv_get_int(n, 0) == 42);

    assert(lv_rm_int(n, 0) == 42);
    assert(lv_length(n) == 0);
)

testcase(
    mixed_operations,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);

    lv_append_int(n, 2);
    lv_append_int(n, 3);
    assert(lv_insert_int(n, 0, 1) == LV_OK);
    assert(lv_insert_int(n, 3, 4) == LV_OK);

    assert(lv_length(n) == 4);
    assert(lv_get_int(n, 0) == 1);
    assert(lv_get_int(n, 1) == 2);
    assert(lv_get_int(n, 2) == 3);
    assert(lv_get_int(n, 3) == 4);

    assert(lv_rm_int(n, 1) == 2);
    assert(lv_length(n) == 3);
    assert(lv_get_int(n, 0) == 1);
    assert(lv_get_int(n, 1) == 3);
    assert(lv_get_int(n, 2) == 4);
)

testcase(
    free,
    Node_int* n = lv_empty_int(NULL);

    for (int i = 0; i < 10; i++) {
      lv_append_int(n, i);
    }

    assert(lv_free_int(n) == LV_OK);
)

tst_execute(
    "Linked List",
    test_empty_list();
    test_append();
    test_getters();
    test_default_allocator();
    test_large_list();
    test_insert();
    test_remove();
    test_from_array();
    test_to_array();
    test_print();
    test_iteration();
    test_empty_getters();
    test_out_of_bounds();
    test_null_guards();
    test_single_item();
    test_mixed_operations();
    test_free();
)
