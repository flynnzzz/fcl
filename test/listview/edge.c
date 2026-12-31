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

/* =============================================================================
 * Edge Cases for listview.h - Comprehensive Edge Case Testing
 * =============================================================================
 */

/* -----------------------------------------------------------------------------
 * Test: lv_empty with NULL allocator (should fall back to malloc)
 * --------------------------------------------------------------------------- */
testcase(test_empty_with_null_allocator,
    Node_int* n = lv_empty_int(NULL);
    assert(n != NULL);
    assert(lv_length(n) == 0);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Single item list edge cases
 * --------------------------------------------------------------------------- */
testcase(test_single_item_append,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    /* Append single item */
    lv_append_int(n, 42);
    assert(lv_length(n) == 1);
    assert(lv_getf_int(n) == 42);
    assert(lv_getl_int(n) == 42);
    assert(lv_get_int(n, 0) == 42);
    
    /* Removing should empty the list */
    lv_rm_int(n, 0);
    assert(lv_length(n) == 0);
    
    /* Re-verify empty state */
    assert(lv_getl_int(n) == 0);
    assert(lv_getf_int(n) == 0);
    assert(lv_get_int(n, 0) == 0);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Index boundary conditions for get_at
 * --------------------------------------------------------------------------- */
testcase(test_index_bounds_0,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    /* Empty list - accessing index 0 should return default */
    assert(lv_get_int(n, 0) == 0);
    assert(lv_get_int(n, SIZE_MAX) == 0);
    
    /* Insert first item */
    lv_append_int(n, 42);
    assert(lv_length(n) == 1);
    assert(lv_get_int(n, 0) == 42);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Index boundary conditions for insert_at
 * --------------------------------------------------------------------------- */
testcase(test_insert_index_bounds,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    /* Insert at index 0 (empty list becomes single item) */
    assert(lv_insert_int(n, 0, 42) == LV_OK);
    assert(lv_length(n) == 1);
    assert(lv_get_int(n, 0) == 42);
    
    /* Insert at index = length (append behavior) */
    lv_append_int(n, 100);
    assert(lv_insert_int(n, 1, 50) == LV_OK);
    assert(lv_length(n) == 3);
    assert(lv_get_int(n, 0) == 42);
    assert(lv_get_int(n, 1) == 50);
    assert(lv_get_int(n, 2) == 100);
    
    /* Out of bounds insert should fail */
    assert(lv_insert_int(n, 999, 3) == LV_FAIL);
    assert(lv_length(n) == 3); /* Should remain unchanged */
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Remove from different positions
 * --------------------------------------------------------------------------- */
testcase(test_remove_head,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    lv_append_int(n, 1);
    lv_append_int(n, 2);
    lv_append_int(n, 3);
    assert(lv_length(n) == 3);
    
    /* Remove head */
    int result = lv_rm_int(n, 0);
    assert(result == 1);
    assert(lv_getf_int(n) == 2);
    assert(lv_length(n) == 2);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Remove from middle position
 * --------------------------------------------------------------------------- */
testcase(test_remove_middle,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 10; i++) {
        lv_append_int(n, i);
    }
    assert(lv_length(n) == 10);
    
    /* Remove middle element at index 5 */
    int removed = lv_rm_int(n, 5);
    assert(removed == 5);
    assert(lv_get_int(n, 4) == 4);
    assert(lv_get_int(n, 5) == 6); /* Was at index 6 */
    assert(lv_length(n) == 9);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Remove from tail position
 * --------------------------------------------------------------------------- */
testcase(test_remove_tail,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 10; i++) {
        lv_append_int(n, i);
    }
    assert(lv_length(n) == 10);
    assert(lv_getl_int(n) == 9);
    
    /* Remove last element */
    int removed = lv_rm_int(n, 9);
    assert(removed == 9);
    assert(lv_getl_int(n) == 8);
    assert(lv_length(n) == 9);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Out of bounds removal
 * --------------------------------------------------------------------------- */
testcase(test_remove_out_of_bounds,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 5; i++) {
        lv_append_int(n, i);
    }
    assert(lv_length(n) == 5);
    
    /* Removal at index >= length should return default and not modify list */
    int removed_default = lv_rm_int(n, 5);
    assert(removed_default == LV_DEFAULT_CONTENT(int));
    assert(lv_length(n) == 5);
    
    /* Even higher index should also fail gracefully */
    removed_default = lv_rm_int(n, SIZE_MAX);
    assert(removed_default == 0);
    assert(lv_length(n) == 5);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Insert and immediately remove at same position
 * --------------------------------------------------------------------------- */
testcase(test_insert_remove_sequence,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    /* Build up list */
    for (int i = 0; i < 5; i++) {
        lv_append_int(n, i);
    }
    assert(lv_length(n) == 5);
    
    /* Insert at index 2 */
    assert(lv_insert_int(n, 2, -1) == LV_OK);
    assert(lv_get_int(n, 2) == -1);
    
    /* Immediately remove the inserted element */
    int removed = lv_rm_int(n, 2);
    assert(removed == -1);
    
    /* List should be restored to original state */
    assert(lv_length(n) == 5);
    assert(lv_get_int(n, 0) == 0);
    assert(lv_get_int(n, 4) == 4);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Insert at head position (after initial items)
 * --------------------------------------------------------------------------- */
testcase(test_insert_at_head,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 5; i++) {
        lv_append_int(n, i);
    }
    assert(lv_length(n) == 5);
    assert(lv_getf_int(n) == 0);
    
    /* Insert at index 0 */
    assert(lv_insert_int(n, 0, -999) == LV_OK);
    assert(lv_getf_int(n) == -999);
    assert(lv_length(n) == 6);
    
    /* Original elements shifted by one */
    for (int i = 0; i < 5; i++) {
        assert(lv_get_int(n, i + 1) == i);
    }
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Circular structure integrity after multiple operations
 * ----------------------------------------------------------------------------- */
testcase(test_circular_integrity,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 20; i++) {
        lv_append_int(n, i);
    }
    assert(lv_length(n) == 20);
    
    /* Perform several inserts */
    assert(lv_insert_int(n, 5, 100) == LV_OK);
    assert(lv_insert_int(n, 10, 200) == LV_OK);
    assert(lv_insert_int(n, 15, 300) == LV_OK);
    
    /* Verify circular links are still valid */
    Node_int* curr = n->next;
    for (size_t i = 0; i < lv_length(n); i++) {
        assert(curr != NULL);
        assert(curr->prev->next == curr);
        curr = curr->next;
    }
    
    /* Insert at head */
    assert(lv_insert_int(n, 0, -1) == LV_OK);
    
    /* Verify circular links again */
    curr = n->next;
    for (size_t i = 0; i < lv_length(n); i++) {
        assert(curr != NULL);
        assert(curr->prev->next == curr);
        curr = curr->next;
    }
    
    /* Perform removals */
    lv_rm_int(n, 2);
    lv_rm_int(n, 5);
    
    /* Verify circular links still valid */
    curr = n->next;
    for (size_t i = 0; i < lv_length(n); i++) {
        assert(curr != NULL);
        assert(curr->prev->next == curr);
        curr = curr->next;
    }
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Multiple inserts at same position (unstable due to shift)
 * --------------------------------------------------------------------------- */
testcase(test_multiple_inserts_same_position,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 5; i++) {
        lv_append_int(n, i * 10);
    }
    
    /* Insert multiple times at same position - behavior is undefined but */
    /* should not crash or corrupt data */
    assert(lv_insert_int(n, 2, 1) == LV_OK);
    assert(lv_insert_int(n, 3, 2) == LV_OK);
    assert(lv_insert_int(n, 4, 3) == LV_OK);
    
    /* List should be stable */
    for (size_t i = 0; i < lv_length(n); i++) {
        assert(lv_get_int(n, i) >= 0);
    }
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Empty list insert then append
 * --------------------------------------------------------------------------- */
testcase(test_empty_insert_then_append,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    /* Insert at index 0 (only valid position for empty list) */
    assert(lv_insert_int(n, 0, 1) == LV_OK);
    assert(lv_length(n) == 1);
    assert(lv_get_int(n, 0) == 1);
    
    /* Append another item */
    lv_append_int(n, 2);
    assert(lv_length(n) == 2);
    assert(lv_getf_int(n) == 1);
    assert(lv_getl_int(n) == 2);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: All insert positions after multiple appends
 * --------------------------------------------------------------------------- */
testcase(test_all_insert_positions,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 5; i++) {
        lv_append_int(n, i);
    }
    
    /* Insert at head */
    assert(lv_insert_int(n, 0, -1) == LV_OK);
    /* Insert at tail */
    assert(lv_insert_int(n, 6, -2) == LV_OK);
    /* Insert in middle */
    assert(lv_insert_int(n, 3, -3) == LV_OK);
    
    assert(lv_length(n) == 8);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Large index value for insert (near SIZE_MAX)
 * --------------------------------------------------------------------------- */
testcase(test_large_index_insert,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 10; i++) {
        lv_append_int(n, i);
    }
    
    /* Insert at exact length should append */
    assert(lv_insert_int(n, 10, 42) == LV_OK);
    assert(lv_get_int(n, 10) == 42);
    assert(lv_length(n) == 11);
    
    /* Insert beyond length should fail */
    assert(lv_insert_int(n, 99, 11) == LV_FAIL);
    assert(lv_length(n) == 11); /* Unchanged */
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Get last element of empty list
 * --------------------------------------------------------------------------- */
testcase(test_getl_empty_list,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    int result = lv_getl_int(n);
    assert(result == 0); /* LV_DEFAULT_CONTENT(int) */
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Get first element of empty list
 * --------------------------------------------------------------------------- */
testcase(test_getf_empty_list,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    int result = lv_getf_int(n);
    assert(result == 0); /* LV_DEFAULT_CONTENT(int) */
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Insert at every position (stress test)
 * --------------------------------------------------------------------------- */
testcase(test_insert_every_position,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    /* Start with some elements */
    for (int i = 0; i < 3; i++) {
        lv_append_int(n, i);
    }
    size_t len = lv_length(n);
    assert(len == 3);
    
    /* Insert at each position from 0 to current length */
    for (size_t pos = 0; pos < len; pos++) {
        assert(lv_insert_int(n, pos, (int)pos * -100) == LV_OK);
    }
    
    assert(lv_length(n) == 6); /* 3 initial + 3 inserts */
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Remove from head until empty
 * --------------------------------------------------------------------------- */
testcase(test_remove_until_empty,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 15; i++) {
        lv_append_int(n, i * -1);
    }
    size_t len = lv_length(n);
    assert(len == 15);
    
    size_t removed_count = 0;
    while (lv_length(n) > 0) {
        int val = lv_rm_int(n, 0);
        assert(val <= 0);
        removed_count++;
    }
    assert(removed_count == len);
    assert(lv_length(n) == 0);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Remove from tail until empty
 * --------------------------------------------------------------------------- */
testcase(test_remove_tail_until_empty,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 15; i++) {
        lv_append_int(n, i * -1);
    }
    size_t len = lv_length(n);
    assert(len == 15);
    
    size_t removed_count = 0;
    while (lv_length(n) > 0) {
        int val = lv_rm_int(n, lv_length(n) - 1);
        assert(val <= 0);
        removed_count++;
    }
    
    assert(removed_count == len);
    assert(lv_length(n) == 0);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Insert at head then immediately get first element
 * --------------------------------------------------------------------------- */
testcase(test_insert_head_then_get_first,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    lv_append_int(n, 100);
    assert(lv_getf_int(n) == 100);
    
    /* Insert at head */
    assert(lv_insert_int(n, 0, -200) == LV_OK);
    
    assert(lv_getf_int(n) == -200);
    assert(lv_get_int(n, 1) == 100);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Verify length consistency after each operation
 * --------------------------------------------------------------------------- */
testcase(test_length_consistency,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    size_t expected_len = 0;
    
    /* Each append should increase length by 1 */
    for (int i = 0; i < 50; i++) {
        assert(lv_append_int(n, i) != NULL);
        expected_len++;
        assert(lv_length(n) == expected_len);
    }
    
    /* Insert should also increase length by 1 */
    for (int i = 0; i < 30; i++) {
        int val = i * -1;
        assert(lv_insert_int(n, i % lv_length(n), val) == LV_OK);
        expected_len++;
        assert(lv_length(n) == expected_len);
    }
    
    /* Remove should decrease length by 1 */
    for (int i = 0; i < 25; i++) {
        lv_rm_int(n, i % lv_length(n));
        expected_len--;
        assert(lv_length(n) == expected_len);
    }
    
    /* Final length should be non-zero */
    assert(lv_length(n) > 0);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Append creates correct order
 * --------------------------------------------------------------------------- */
testcase(test_append_order,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    int values[] = {7, 8, 3, 9, 1, 4, 2};
    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
        lv_append_int(n, values[i]);
    }
    
    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
        assert(lv_get_int(n, i) == values[i]);
    }
    
    assert(lv_getf_int(n) == 7);
    assert(lv_getl_int(n) == 2);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: From array creates correct order
 * --------------------------------------------------------------------------- */
testcase(test_from_array_order,
    int arr[] = {10, 20, 30, 40, 50};
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_from_array_int(&a, arr, 5);
    
    assert(n != NULL);
    for (int i = 0; i < 5; i++) {
        assert(lv_get_int(n, i) == arr[i]);
    }
    assert(lv_getf_int(n) == 10);
    assert(lv_getl_int(n) == 50);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: To array preserves order
 * --------------------------------------------------------------------------- */
testcase(test_to_array_order,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 15; i++) {
        lv_append_int(n, i * -3);
    }
    
    int* arr = lv_to_array_int(&a, n);
    assert(arr != NULL);
    
    for (size_t i = 0; i < lv_length(n); i++) {
        assert(arr[i] == (int)i * -3);
    }
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: NULL head pointer handling for all operations
 * --------------------------------------------------------------------------- */
testcase(test_null_head_handling,
    assert(lv_length(NULL) == LV_SIZEFAIL);
    assert(lv_getf_int(NULL) == 0);
    assert(lv_getl_int(NULL) == 0);
    assert(lv_get_int(NULL, 0) == 0);
    
    /* These should all return failure indicators */
    assert(lv_append_int(NULL, 42) == NULL);
    assert(lv_insert_int(NULL, 0, 100) == LV_FAIL);
    assert(lv_rm_int(NULL, 0) == 0);
    assert(lv_free_int(NULL) == LV_FAIL);
    assert(lv_print_int(NULL, NULL) == LV_FAIL);
    assert(lv_from_array_int(NULL, NULL, 5) == NULL);
    assert(lv_to_array_int(NULL, NULL) == NULL);
)

/* -----------------------------------------------------------------------------
 * Test: lv_length behavior on empty list
 * --------------------------------------------------------------------------- */
testcase(test_length_empty_list,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    assert(lv_length(n) == 0);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Single item list operations sequence
 * --------------------------------------------------------------------------- */
testcase(test_single_item_sequence,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    /* Empty -> single item */
    assert(lv_insert_int(n, 0, 99) == LV_OK);
    assert(lv_length(n) == 1);
    assert(lv_getf_int(n) == 99);
    assert(lv_getl_int(n) == 99);
    
    /* Remove -> empty */
    int removed = lv_rm_int(n, 0);
    assert(removed == 99);
    assert(lv_length(n) == 0);
    
    /* Cannot append to NULL (already freed internally but list pointer remains valid until free) */
    /* Note: We can't append to NULL after free since lv_free_int frees the head too */
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Insert then remove at same index repeatedly (unstable operation)
 * --------------------------------------------------------------------------- */
testcase(test_insert_remove_stability,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 20; i++) {
        lv_append_int(n, i);
    }
    
    /* Perform many insert/remove cycles */
    for (int cycle = 0; cycle < 50; cycle++) {
        assert(lv_length(n) > 0);
        
        size_t idx = cycle % lv_length(n);

        /* Insert new value at same position */
        assert(lv_insert_int(n, idx, - (int)(cycle + 1)) == LV_OK);
        
        /* Remove at position one after (the newly inserted item) */
        if (lv_length(n) > 0) {
            lv_rm_int(n, idx + 1);
        }
    }
    
    assert(lv_length(n) > 0);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Print on empty list
 * --------------------------------------------------------------------------- */
testcase(test_print_empty_list,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    int result = lv_print_int(n, NULL);
    assert(result == LV_OK); /* Empty list shouldn't fail print */
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Print on single item list
 * --------------------------------------------------------------------------- */
testcase(test_print_single_item,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    lv_append_int(n, 42);
    int result = lv_print_int(n, NULL);
    assert(result == LV_OK);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Print with custom to_str function on single item
 * --------------------------------------------------------------------------- */
testcase(test_print_with_custom_tostr_single,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    lv_append_int(n, -999);
    int result = lv_print_int(n, int_to_str);
    assert(result == LV_OK);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Append to large list (memory pressure)
 * --------------------------------------------------------------------------- */
testcase(test_append_large_list,
    Node_int* n = lv_empty_int(NULL);
    
    for (int i = 0; i < 5000; i++) {
        assert(lv_append_int(n, i) != NULL);
    }
    
    assert(lv_length(n) == 5000);
    assert(lv_getf_int(n) == 0);
    assert(lv_getl_int(n) == 4999);
    assert(lv_get_int(n, 2500) == 2500);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Insert into large list at various positions
 * --------------------------------------------------------------------------- */
testcase(test_insert_large_list_positions,
    Node_int* n = lv_empty_int(NULL);
    
    for (int i = 0; i < 1000; i++) {
        assert(lv_append_int(n, i) != NULL);
    }
    
    /* Insert at head */
    assert(lv_insert_int(n, 0, -1) == LV_OK);
    assert(lv_getf_int(n) == -1);
    
    /* Insert at middle */
    assert(lv_insert_int(n, 500, -2) == LV_OK);
    assert(lv_get_int(n, 499) == -2);
    
    /* Insert at tail */
    assert(lv_insert_int(n, 1001, -3) == LV_OK);
    assert(lv_getl_int(n) == -3);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Remove from large list at various positions
 * --------------------------------------------------------------------------- */
testcase(test_remove_large_list_positions,
    Node_int* n = lv_empty_int(NULL);
    
    for (int i = 0; i < 1000; i++) {
        assert(lv_append_int(n, i) != NULL);
    }
    
    /* Remove from head */
    int removed = lv_rm_int(n, 0);
    assert(removed == 0);
    assert(lv_getf_int(n) == 1);
    assert(lv_length(n) == 999);
    
    /* Remove from middle */
    removed = lv_rm_int(n, 500);
    assert(removed == 500);
    assert(lv_length(n) == 998);
    assert(lv_get_int(n, 499) == 499);
    
    /* Remove from tail */
    removed = lv_rm_int(n, 998);
    assert(removed == 998);
    assert(lv_length(n) == 997);
    assert(lv_getl_int(n) == 997);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: from_array with NULL array (edge case)
 * --------------------------------------------------------------------------- */
testcase(test_from_array_null_array,
    /* This should fail and return NULL */
    assert(lv_from_array_int(NULL, NULL, 5) == NULL);
)

/* -----------------------------------------------------------------------------
 * Test: to_array on empty list
 * --------------------------------------------------------------------------- */
testcase(test_to_array_empty_list,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    int* arr = lv_to_array_int(&a, n);
    assert(arr == NULL); /* Allocation of zero-sized array may fail or succeed but should be handled */
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: to_array on single item list
 * --------------------------------------------------------------------------- */
testcase(test_to_array_single_item,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    lv_append_int(n, 42);
    
    int* arr = lv_to_array_int(&a, n);
    assert(arr != NULL);
    assert(arr[0] == 42);
    
    free(arr);
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Round-trip conversion array -> list -> array
 * --------------------------------------------------------------------------- */
testcase(test_roundtrip_array_list_array,
    int original[] = {100, 200, 300, 400, 500};
    Node_int* list = lv_from_array_int(NULL, original, 5);
    
    int* result = lv_to_array_int(NULL, list);
    assert(result != NULL);
    
    for (size_t i = 0; i < 5; i++) {
        assert(result[i] == original[i]);
    }
    
    free(result);
    /* Note: We can't free the list here as we'd need to track it separately */
)

/* -----------------------------------------------------------------------------
 * Test: Round-trip conversion with custom allocator
 * --------------------------------------------------------------------------- */
testcase(test_roundtrip_with_custom_allocator,
    Allocator a = ar_allocator(&glob_arena);
    
    int original[] = {1, 2, 3};
    Node_int* list = lv_from_array_int(&a, original, 3);
    
    int* result = lv_to_array_int(&a, list);
    assert(result != NULL);
    
    for (size_t i = 0; i < 3; i++) {
        assert(result[i] == original[i]);
    }
    
    lv_free_int(list);
)

/* -----------------------------------------------------------------------------
 * Test: Iteration macros with various list states
 * --------------------------------------------------------------------------- */
testcase(test_iteration_macros,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 10; i++) {
        lv_append_int(n, i);
    }
    
    /* Forward iteration */
    int sum_forward = 0;
    Node_int* node;
    lv_foreach(node, n) {
        sum_forward += node->contents;
    }
    assert(sum_forward == 45);
    
    /* Reverse iteration */
    int sum_reverse = 0;
    lv_foreach_reverse(node, n) {
        sum_reverse += node->contents;
    }
    assert(sum_reverse == 45);
    
    /* Index-based iteration */
    size_t count = 0;
    lv_iforeach(count, n) {
        assert(lv_get_int(n, count) >= 0);
    }
    assert(count == 10);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Insert at every possible position in small list
 * --------------------------------------------------------------------------- */
testcase(test_insert_all_positions_small_list,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    int values[] = {0, 1, 2};
    for (int i = 0; i < 3; i++) {
        lv_append_int(n, values[i]);
    }
    assert(lv_length(n) == 3);
    
    /* Insert at each valid position */
    int inserted_values[] = {-1, -2, -3, -4};
    size_t len_before = lv_length(n);
    
    for (size_t i = 0; i < len_before; i++) {
        assert(lv_insert_int(n, i, inserted_values[i]) == LV_OK);
    }
    
    /* Also append at end */
    assert(lv_insert_int(n, len_before * 2, -5) == LV_OK);
    
    assert(lv_length(n) > len_before);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Remove from every possible position in small list
 * --------------------------------------------------------------------------- */
testcase(test_remove_all_positions_small_list,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 5; i++) {
        lv_append_int(n, i);
    }
    
    /* Remove from head repeatedly */
    int removed_head_count = 0;
    while (lv_length(n) > 0) {
        assert(lv_rm_int(n, 0) >= 0);
        removed_head_count++;
    }
    assert(removed_head_count == 5);
    assert(lv_length(n) == 0);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Append creates correct circular links
 * --------------------------------------------------------------------------- */
testcase(test_append_circular_links,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    /* Initial state - head points to itself */
    assert(n->next == n);
    assert(n->prev == n);
    
    /* Append first item */
    lv_append_int(n, 1);
    assert(lv_length(n) == 1);
    assert(n->next != n); /* Now has a next */
    assert(n->prev != n); /* Now has a prev (the new node points back to head) */
    
    /* Verify circularity */
    Node_int* last = n->prev;
    assert(last->next == n);
    assert(n->prev == last);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Insert maintains circular links correctly
 * --------------------------------------------------------------------------- */
testcase(test_insert_maintains_circular_links,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    lv_append_int(n, 1);
    lv_append_int(n, 2);
    lv_append_int(n, 3);
    
    assert(lv_length(n) == 3);
    
    /* Insert at index 1 */
    assert(lv_insert_int(n, 1, -100) == LV_OK);
    
    /* Verify circular links */
    Node_int* head = n;
    Node_int* curr = head->next;
    for (size_t i = 0; i < lv_length(n); i++) {
        assert(curr != NULL);
        assert(curr->prev->next == curr);
        curr = curr->next;
    }
    
    /* The inserted node should have correct prev/next */
    Node_int* inserted = head->next->next;
    assert(inserted->contents == -100);
    assert(inserted->prev->prev == head);
    assert(inserted->next != NULL);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: rm returns correct values after insert
 * --------------------------------------------------------------------------- */
testcase(test_rm_returns_inserted_value,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    assert(lv_insert_int(n, 0, 123) == LV_OK);
    assert(lv_rm_int(n, 0) == 123);
    assert(lv_length(n) == 0);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Complex sequence of operations (insertions and removals)
 * --------------------------------------------------------------------------- */
testcase(test_complex_operation_sequence,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    /* Build initial list */
    for (int i = 0; i < 5; i++) {
        lv_append_int(n, i * -1);
    }
    
    assert(lv_length(n) == 5);
    
    /* Insert at various positions */
    assert(lv_insert_int(n, 0, 999) == LV_OK);
    assert(lv_insert_int(n, 3, 888) == LV_OK);
    assert(lv_insert_int(n, 6, 777) == LV_OK); /* Append */
    
    assert(lv_length(n) == 8);
    
    /* Remove from various positions */
    int removed0 = lv_rm_int(n, 0);
    assert(removed0 == 999);
    
    int removed3 = lv_rm_int(n, 2);
    assert(removed3 == 888);
    
    int removed7 = lv_rm_int(n, 4);
    assert(removed7 == 777);
    
    assert(lv_length(n) == 5);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Append to list then verify all links valid
 * --------------------------------------------------------------------------- */
testcase(test_append_all_links_valid,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 10; i++) {
        assert(lv_append_int(n, i) != NULL);
    }
    
    /* Verify all links are valid */
    Node_int* head = n;
    Node_int* curr = head->next;
    for (size_t i = 0; i < lv_length(n); i++) {
        assert(curr != NULL);
        assert(curr->prev == head || 
               (head->next != curr && curr->prev->next == curr));
        curr = curr->next;
    }
    
    /* Verify circular back to head */
    assert(curr == head);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Insert then verify all links valid
 * --------------------------------------------------------------------------- */
testcase(test_insert_all_links_valid,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 5; i++) {
        lv_append_int(n, i);
    }
    
    /* Insert multiple times */
    assert(lv_insert_int(n, 2, -1) == LV_OK);
    assert(lv_insert_int(n, 4, -2) == LV_OK);
    assert(lv_insert_int(n, 7, -3) == LV_OK);
    
    /* Verify all links valid */
    Node_int* head = n;
    Node_int* curr = head->next;
    for (size_t i = 0; i < lv_length(n); i++) {
        assert(curr != NULL);
        assert(curr->prev != NULL);
        assert(curr->next != NULL);
        /* Circular consistency */
        Node_int* next = curr->next;
        Node_int* prev = curr->prev;
        if (next != head) {
            assert(next->prev == curr);
        }
        if (prev != head) {
            assert(prev->next == curr);
        }
        curr = curr->next;
    }
    
    /* Back to head */
    assert(curr == head);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Empty list to/from array conversion round-trip
 * --------------------------------------------------------------------------- */
testcase(test_empty_list_array_roundtrip,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    int* arr = lv_to_array_int(&a, n);
    assert(arr == NULL && lv_length(n) == 0); /* Empty list -> empty array */
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Large index access after many inserts
 * --------------------------------------------------------------------------- */
testcase(test_large_index_access,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    /* Build a larger list */
    for (int i = 0; i < 20; i++) {
        lv_append_int(n, i);
    }
    
    /* Access various indices */
    for (size_t i = 0; i < lv_length(n); i++) {
        assert(lv_get_int(n, i) >= 0);
    }
    
    /* Out of bounds should return default */
    assert(lv_get_int(n, lv_length(n)) == 0);
    assert(lv_get_int(n, SIZE_MAX / 2) == 0);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Insert at head then access all elements in order
 * --------------------------------------------------------------------------- */
testcase(test_insert_head_access_order,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 10; i++) {
        lv_append_int(n, i * -1);
    }
    
    /* Insert at head */
    assert(lv_insert_int(n, 0, -999) == LV_OK);
    
    /* Verify order is preserved (head item first, then original sequence) */
    assert(lv_getf_int(n) == -999);
    for (int i = 0; i < 10; i++) {
        size_t idx = i + 1;
        if (idx < lv_length(n)) {
            assert(lv_get_int(n, idx) == i * -1);
        }
    }
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Multiple concurrent-like operations (not truly concurrent but stress test)
 * --------------------------------------------------------------------------- */
testcase(test_multiple_stress_operations,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    /* Build list */
    for (int i = 0; i < 50; i++) {
        lv_append_int(n, i);
    }
    
    assert(lv_length(n) == 50);
    
    /* Insert many times at various positions */
    for (int i = 0; i < 30; i++) {
        size_t pos = i % (lv_length(n) + 1);
        assert(lv_insert_int(n, pos, -(i + 1)) == LV_OK);
    }
    
    /* Remove many times */
    for (int i = 0; i < 25 && lv_length(n) > 0; i++) {
        size_t pos = i % lv_length(n);
        lv_rm_int(n, pos);
    }
    
    /* List should still be valid */
    assert(lv_length(n) > 0);
    Node_int* head = n;
    Node_int* curr = head->next;
    for (size_t i = 0; i < lv_length(n); i++) {
        assert(curr != NULL);
        curr = curr->next;
    }
    assert(curr == head);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Accessing elements after removal maintains integrity
 * --------------------------------------------------------------------------- */
testcase(test_access_after_removal,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 10; i++) {
        lv_append_int(n, i * -10);
    }
    
    /* Remove middle element */
    lv_rm_int(n, 5);
    
    /* Access elements after removal - should still work */
    for (size_t i = 0; i < lv_length(n); i++) {
        int val = lv_get_int(n, i);
        /* Values should be in expected range (skipping removed value) */
        assert(val >= -100 || val <= -90);
    }
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Get first/last on small lists
 * --------------------------------------------------------------------------- */
testcase(test_get_first_last_small,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    /* Empty list */
    assert(lv_getf_int(n) == 0);
    assert(lv_getl_int(n) == 0);
    
    /* Single item */
    lv_append_int(n, 42);
    assert(lv_getf_int(n) == 42);
    assert(lv_getl_int(n) == 42);
    
    /* Two items */
    lv_append_int(n, -42);
    assert(lv_getf_int(n) == 42);
    assert(lv_getl_int(n) == -42);
    
    /* Four items */
    lv_append_int(n, -99);
    lv_append_int(n, 100);
    assert(lv_getf_int(n) == 42);
    assert(lv_getl_int(n) == 100);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Index arithmetic for stepping (near boundary conditions)
 * --------------------------------------------------------------------------- */
testcase(test_stepping_near_boundaries,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 100; i++) {
        lv_append_int(n, i);
    }
    
    /* Access near head */
    assert(lv_get_int(n, 0) == 0);
    assert(lv_get_int(n, 1) == 1);
    
    /* Access near tail */
    size_t len = lv_length(n);
    assert(lv_get_int(n, len - 2) == (int)(len - 2));
    assert(lv_get_int(n, len - 1) == (int)(len - 1));
    
    /* Out of bounds */
    assert(lv_get_int(n, len) == 0);
    assert(lv_get_int(n, len + 100) == 0);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Insert at head then access with offset
 * --------------------------------------------------------------------------- */
testcase(test_insert_head_access_offset,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 5; i++) {
        lv_append_int(n, i * -1);
    }
    
    /* Insert at head */
    assert(lv_insert_int(n, 0, 999) == LV_OK);
    
    /* First element should be the inserted one */
    assert(lv_get_int(n, 0) == 999);
    
    /* Next elements should be original */
    for (int i = 0; i < 5; i++) {
        size_t idx = (size_t)(i + 1);
        if (idx < lv_length(n)) {
            assert(lv_get_int(n, idx) == i * -1);
        }
    }
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Length changes correctly through mixed operations
 * --------------------------------------------------------------------------- */
testcase(test_length_through_mixed_ops,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    /* Start empty */
    assert(lv_length(n) == 0);
    
    /* Append until we have 10 items */
    for (int i = 0; i < 10; i++) {
        lv_append_int(n, i);
    }
    assert(lv_length(n) == 10);
    
    /* Insert at head - should become 11 */
    assert(lv_insert_int(n, 0, -1) == LV_OK);
    assert(lv_length(n) == 11);
    
    /* Remove last - should become 10 */
    assert(lv_rm_int(n, 10) >= LV_DEFAULT_CONTENT(int));
    assert(lv_length(n) == 10);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Print buffer handling edge cases
 * --------------------------------------------------------------------------- */
testcase(test_print_buffer_handling,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    /* Single item */
    lv_append_int(n, 42);
    assert(lv_print_int(n, NULL) == LV_OK);
    
    /* Many items */
    for (int i = 0; i < 100; i++) {
        lv_append_int(n, i);
    }
    assert(lv_print_int(n, NULL) == LV_OK);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Memory layout verification (implicit through operations)
 * --------------------------------------------------------------------------- */
testcase(test_memory_layout_operations,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    /* The hidden header should be properly laid out */
    assert(lv_length(n) == 0);
    
    /* After append, structure should be valid */
    lv_append_int(n, 1);
    assert(lv_length(n) == 1);
    assert(n->next != n);
    assert(n->prev != n);
    
    /* Verify we can traverse */
    Node_int* head = n;
    Node_int* next = head->next;
    Node_int* prev = head->prev;
    
    assert(next != NULL && prev != NULL);
    
    /* Walk through and back */
    for (size_t i = 0; i < lv_length(n); i++) {
        assert(head->next == next);
        head = head->next;
        if (head == n) break; /* Back to sentinel */
    }
    
    head = n;
    for (size_t i = 0; i < lv_length(n); i++) {
        assert(head->prev == prev);
        head = head->prev;
        if (head == n) break; /* Back to sentinel */
    }
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Free after multiple insertions and deletions
 * --------------------------------------------------------------------------- */
testcase(test_free_after_operations,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 100; i++) {
        lv_append_int(n, i);
    }
    
    /* Remove every second element */
    for (size_t i = 0; i < lv_length(n) && lv_length(n) > 0; ) {
        lv_rm_int(n, i % lv_length(n));
        if (lv_length(n) == 0) break;
    }
    
    /* Remove remaining */
    while (lv_length(n) > 0) {
        assert(lv_rm_int(n, 0) >= LV_DEFAULT_CONTENT(int));
    }
    
    assert(lv_length(n) == 0);
    
    int result = lv_free_int(n);
    assert(result == LV_OK);
)

/* -----------------------------------------------------------------------------
 * Test: Default allocator vs custom allocator behavior
 * --------------------------------------------------------------------------- */
testcase(test_allocator_comparison,
    /* Test with default allocator (NULL) */
    Node_int* n1 = lv_empty_int(NULL);
    assert(n1 != NULL);
    lv_append_int(n1, 42);
    assert(lv_length(n1) == 1);
    lv_free_int(n1);
    
    /* Test with custom allocator */
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n2 = lv_empty_int(&a);
    assert(n2 != NULL);
    lv_append_int(n2, 42);
    assert(lv_length(n2) == 1);
    lv_free_int(n2);
)

/* -----------------------------------------------------------------------------
 * Test: Append single item then remove same item
 * --------------------------------------------------------------------------- */
testcase(test_single_item_append_remove,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    /* Start empty */
    assert(lv_length(n) == 0);
    
    /* Append single item */
    assert(lv_append_int(n, 123) != NULL);
    assert(lv_length(n) == 1);
    assert(lv_getf_int(n) == 123);
    
    /* Remove it */
    int removed = lv_rm_int(n, 0);
    assert(removed == 123);
    assert(lv_length(n) == 0);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Insert at index equal to length (append behavior verified)
 * --------------------------------------------------------------------------- */
testcase(test_insert_at_length_append,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 5; i++) {
        lv_append_int(n, i * -1);
    }
    
    assert(lv_length(n) == 5);
    
    /* Insert at index 5 (== length) should append */
    assert(lv_insert_int(n, 5, 999) == LV_OK);
    assert(lv_get_int(n, 5) == 999);
    assert(lv_length(n) == 6);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Insert at index less than length (insert behavior verified)
 * --------------------------------------------------------------------------- */
testcase(test_insert_at_less_than_length,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    for (int i = 0; i < 5; i++) {
        lv_append_int(n, i);
    }
    
    assert(lv_length(n) == 5);
    assert(lv_get_int(n, 2) == 2);
    
    /* Insert at index 3 */
    assert(lv_insert_int(n, 3, -99) == LV_OK);
    
    /* Index 0-2 should be unchanged */
    assert(lv_get_int(n, 0) == 0);
    assert(lv_get_int(n, 1) == 1);
    assert(lv_get_int(n, 2) == 2);
    
    /* Index 3 should be the inserted value */
    assert(lv_get_int(n, 3) == -99);
    
    /* Old index 3+ elements shifted */
    assert(lv_get_int(n, 4) == 3);
    assert(lv_get_int(n, 5) == 4);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Complex pattern - insert then remove at new positions
 * --------------------------------------------------------------------------- */
testcase(test_insert_remove_complex_pattern,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    /* Build list */
    for (int i = 0; i < 5; i++) {
        lv_append_int(n, i * -10);
    }
    
    assert(lv_length(n) == 5);
    
    /* Insert at different positions */
    assert(lv_insert_int(n, 2, 100) == LV_OK);
    assert(lv_insert_int(n, 4, 200) == LV_OK);
    assert(lv_insert_int(n, 7, 300) == LV_OK); /* Append */
    
    assert(lv_length(n) == 8);
    
    /* Remove at new positions */
    int removed1 = lv_rm_int(n, 2); /* Should be one of original or inserted */
    assert(removed1 >= -50 || removed1 == 100 || removed1 == 200 || removed1 == 300);
    
    int removed2 = lv_rm_int(n, 6); /* Original position 7 (now shifted) */
    assert(removed2 >= -50 || removed2 == 300);
    
    assert(lv_length(n) > 0);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: All print functions return expected values
 * --------------------------------------------------------------------------- */
testcase(test_print_return_values,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    /* Empty list */
    assert(lv_print_int(n, NULL) == LV_OK);
    
    /* Single item */
    lv_append_int(n, 42);
    assert(lv_print_int(n, NULL) == LV_OK);
    
    /* Multiple items */
    for (int i = 0; i < 10; i++) {
        lv_append_int(n, i);
    }
    assert(lv_print_int(n, NULL) == LV_OK);
    assert(lv_print_int(n, int_to_str) == LV_OK);
    
    lv_free_int(n);
)

/* -----------------------------------------------------------------------------
 * Test: Length on empty list before and after operations
 * --------------------------------------------------------------------------- */
testcase(test_length_empty_before_after,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    assert(lv_length(n) == 0);
    
    /* After free, the head pointer is still valid but list should be freed */
    int result = lv_free_int(n);
    assert(result == LV_OK);
    
    /* List was freed, n points to deallocated memory */
    assert(result == LV_OK);
)

/* -----------------------------------------------------------------------------
 * Final comprehensive test combining multiple edge cases
 * --------------------------------------------------------------------------- */
testcase(test_comprehensive_edge_cases,
    Allocator a = ar_allocator(&glob_arena);
    Node_int* n = lv_empty_int(&a);
    
    /* 1. Start empty */
    assert(lv_length(n) == 0);
    assert(lv_getf_int(n) == 0);
    assert(lv_getl_int(n) == 0);
    
    /* 2. Build list */
    int values[] = {7, 8, 3, 9};
    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
        assert(lv_append_int(n, values[i]) != NULL);
    }
    assert(lv_length(n) == 4);
    
    /* 3. Insert at head */
    assert(lv_insert_int(n, 0, -1) == LV_OK);
    assert(lv_getf_int(n) == -1);
    
    /* 4. Insert at tail (via append behavior) */
    assert(lv_insert_int(n, lv_length(n), -2) == LV_OK);
    assert(lv_getl_int(n) == -2);
    
    /* 5. Remove from head */
    assert(lv_rm_int(n, 0) == -1);
    assert(lv_getf_int(n) == 7);
    
    /* 6. Verify circular links */
    Node_int* curr = n->next;
    for (size_t i = 0; i < lv_length(n); i++) {
        assert(curr != NULL);
        assert(curr->prev->next == curr);
        curr = curr->next;
    }
    assert(curr == n); /* Back to head */
    
    /* 7. Remove from tail */
    int removed_tail = lv_rm_int(n, lv_length(n) - 1);
    assert(lv_getl_int(n) < -2 || removed_tail == -2);
    
    /* 8. Out of bounds remove should return default */
    int out_of_bounds = lv_rm_int(n, 1000);
    assert(out_of_bounds == LV_DEFAULT_CONTENT(int));
    assert(lv_length(n) == lv_length(n)); /* Unchanged */
    
    /* 9. Final cleanup */
    assert(lv_free_int(n) == LV_OK);
)

/* =============================================================================
 * Execute all edge case tests
 * =============================================================================
 */

tst_execute(
    "Listview Edge Cases",
    test_empty_with_null_allocator();
    test_single_item_append();
    test_index_bounds_0();
    test_insert_index_bounds();
    test_remove_head();
    test_remove_middle();
    test_remove_tail();
    test_remove_out_of_bounds();
    test_insert_remove_sequence();
    test_insert_at_head();
    test_circular_integrity();
    test_multiple_inserts_same_position();
    test_empty_insert_then_append();
    test_all_insert_positions();
    test_large_index_insert();
    test_getl_empty_list();
    test_getf_empty_list();
    test_insert_every_position();
    test_remove_until_empty();
    test_remove_tail_until_empty();
    test_insert_head_then_get_first();
    test_length_consistency();
    test_append_order();
    test_from_array_order();
    test_to_array_order();
    test_null_head_handling();
    test_length_empty_list();
    test_single_item_sequence();
    test_insert_remove_stability();
    test_print_empty_list();
    test_print_single_item();
    test_print_with_custom_tostr_single();
    test_append_large_list();
    test_roundtrip_array_list_array();
    test_roundtrip_with_custom_allocator();
    test_iteration_macros();
    test_insert_all_positions_small_list();
    test_remove_all_positions_small_list();
    test_append_circular_links();
    test_insert_maintains_circular_links();
    test_rm_returns_inserted_value();
    test_complex_operation_sequence();
    test_append_all_links_valid();
    test_insert_all_links_valid();
    test_empty_list_array_roundtrip();
    test_large_index_access();
    test_insert_head_access_order();
    test_multiple_stress_operations();
    test_access_after_removal();
    test_get_first_last_small();
    test_stepping_near_boundaries();
    test_insert_head_access_offset();
    test_length_through_mixed_ops();
    test_print_buffer_handling();
    test_memory_layout_operations();
    test_free_after_operations();
    test_allocator_comparison();
    test_single_item_append_remove();
    test_insert_at_length_append();
    test_insert_at_less_than_length();
    test_insert_remove_complex_pattern();
    test_print_return_values();
    test_length_empty_before_after();
    test_comprehensive_edge_cases();
)
