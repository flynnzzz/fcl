#define FCL_ARENA_IMPL
#include "../../test.h"
#include "../../arena.h"
#define FCL_LISTVIEW_IMPL
#include "../../listview.h"

ARENA_GLOB_INIT(glob_arena, MiB(10));

LISTVIEW_DEFINE(int, int);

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
      lv_append_int(&a, n, i);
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
      lv_append_int(&a, n, i);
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
      lv_append_int(NULL, n, i);
    }
    assert(lv_length(n) == 100);

    assert(lv_getl_int(n) == 99);
    assert(lv_getf_int(n) == 0);
    assert(lv_get_int(n, 50) == 50);

    lv_free_int(NULL, n);
)

testcase(
    large_list,
    Node_int* n = lv_empty_int(NULL);

    for (int i = 0; i < 1000; i++) {
      lv_append_int(NULL, n, i);
    }
    assert(lv_length(n) == 1000);

    assert(lv_getl_int(n) == 999);
    assert(lv_getf_int(n) == 0);
    assert(lv_get_int(n, 500) == 500);

    lv_free_int(NULL, n);
)

testcase(
    insert,
    Node_int* n = lv_empty_int(NULL);
    Allocator a = ar_allocator(&glob_arena);

    for (int i = 0; i < 100; i++) {
      lv_append_int(&a, n, i);
    }

    // insert in the middle
    assert(lv_insert_int(&a, n, 50, 50));
    assert(lv_get_int(n, 50) == 50);
    assert(lv_get_int(n, 51) == 50);
    assert(lv_length(n) == 101);

    // insert at the end
    assert(lv_insert_int(&a, n, 101, 101));
    assert(lv_get_int(n, 101) == 101);
    assert(lv_length(n) == 102);

    // insert at the start
    assert(lv_insert_int(&a, n, 0, 0));
    assert(lv_get_int(n, 0) == 0);
    assert(lv_length(n) == 103);
)

testcase(
    remove,
    Node_int* n = lv_empty_int(NULL);
    Allocator a = ar_allocator(&glob_arena);

    for (int i = 0; i < 100; i++) {
      lv_append_int(&a, n, i);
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

tst_execute(
    "Linked List",
    test_empty_list();
    test_append();
    test_getters();
    test_default_allocator();
    test_large_list();
    test_insert();
    test_remove();
)
