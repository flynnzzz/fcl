#define FCL_ARENA_IMPL
#include "../../test.h"
#include "../../arena.h"
#include "ll_test_int.h"

ARENA_GLOB_INIT(glob_arena, MiB(10));

testcase(
    empty_list,
    Allocator a = ar_allocator(&glob_arena);
    Node* empty = ll_empty(&a);
    assert(ll_length(empty) == 0);
)

testcase(
    append,
    Allocator a = ar_allocator(&glob_arena);
    Node* n = ll_empty(&a);
    assert(ll_length(n) == 0);

    for (int i = 0; i < 100; i++) {
      ll_append(&a, n, i);
    }
    for (int i = 0; i < 100; i++) {
      assert(ll_get(n, i) == i);
    }

    assert(ll_length(n) == 100);
)

testcase(
    getters,
    Allocator a = ar_allocator(&glob_arena);
    Node* n = ll_empty(&a);

    for (int i = 0; i < 100; i++) {
      ll_append(&a, n, i);
    }
    assert(ll_length(n) == 100);

    assert(ll_getl(n) == 99);
    assert(ll_getf(n) == 0);
    assert(ll_get(n, 50) == 50);
)

testcase(
    default_allocator,
    Node* n = ll_empty(NULL);

    for (int i = 0; i < 100; i++) {
      ll_append(NULL, n, i);
    }
    assert(ll_length(n) == 100);

    assert(ll_getl(n) == 99);
    assert(ll_getf(n) == 0);
    assert(ll_get(n, 50) == 50);

    ll_free(NULL, n);
)

testcase(
    large_list,
    Node* n = ll_empty(NULL);

    for (int i = 0; i < 1000; i++) {
      ll_append(NULL, n, i);
    }
    assert(ll_length(n) == 1000);

    assert(ll_getl(n) == 999);
    assert(ll_getf(n) == 0);
    assert(ll_get(n, 500) == 500);

    ll_free(NULL, n);
)

testcase(
    insert,
    Node* n = ll_empty(NULL);
    Allocator a = ar_allocator(&glob_arena);

    for (int i = 0; i < 100; i++) {
      ll_append(&a, n, i);
    }

    // insert in the middle
    assert(ll_insert(&a, n, 50, 50));
    assert(ll_get(n, 50) == 50);
    assert(ll_get(n, 51) == 50);
    assert(ll_length(n) == 101);

    // insert at the end
    assert(ll_insert(&a, n, 101, 101));
    assert(ll_get(n, 101) == 101);
    assert(ll_length(n) == 102);

    // insert at the start
    assert(ll_insert(&a, n, 0, 0));
    assert(ll_get(n, 0) == 0);
    assert(ll_length(n) == 103);
)

testcase(
    remove,
    Node* n = ll_empty(NULL);
    Allocator a = ar_allocator(&glob_arena);

    for (int i = 0; i < 100; i++) {
      ll_append(&a, n, i);
    }

    // remove 0: 0
    ll_rm(n, 0);
    assert(ll_get(n, 0) == 1);
    assert(ll_length(n) == 99);

    // remove 0: 1
    ll_rm(n, 0);
    assert(ll_get(n, 0) == 2);
    assert(ll_length(n) == 98);

    // remove 97: 99
    ll_rm(n, 97);
    assert(ll_get(n, 96) == 98);
    assert(ll_length(n) == 97);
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
