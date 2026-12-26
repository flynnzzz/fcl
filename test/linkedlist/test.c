#define FCL_ARENA_IMPL
#include "../../test.h"
#include "../../arena.h"
#include "ll_test_int.h"

ARENA_GLOB_INIT(glob_arena, MiB(1));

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
      assert(ll_iget(n, i) == i);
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

    assert(ll_lget(n) == 99);
    assert(ll_fget(n) == 0);
    assert(ll_iget(n, 50) == 50);
)

testcase(
    default_allocator,
    Node* n = ll_empty(NULL);

    for (int i = 0; i < 100; i++) {
      ll_append(NULL, n, i);
    }
    assert(ll_length(n) == 100);

    assert(ll_lget(n) == 99);
    assert(ll_fget(n) == 0);
    assert(ll_iget(n, 50) == 50);

    ll_free(NULL, n);
)

testcase(
    large_list,
    Node* n = ll_empty(NULL);

    for (int i = 0; i < 1000; i++) {
      ll_append(NULL, n, i);
    }
    assert(ll_length(n) == 1000);

    assert(ll_lget(n) == 999);
    assert(ll_fget(n) == 0);
    assert(ll_iget(n, 500) == 500);

    ll_free(NULL, n);
)

tst_execute(
    "Linked List",
    test_empty_list();
    test_append();
    test_getters();
    test_default_allocator();
    test_large_list();
)
