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


tst_execute(
    "Linked List",
    test_empty_list();
    test_append();
    )
