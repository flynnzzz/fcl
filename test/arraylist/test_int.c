/*
 * test.c
 *
 * Test cases for raw integer type.
 * Written with the help of a coding agent running locally.
 */

#define FCL_ARRAYLIST_IMPL
#include "../../arraylist.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#define TEST(name)                                                             \
  printf("Running %s... ", #name);                                             \
  fflush(stdout);
#define PASS() printf(" > PASSED\n")

typedef int T;

ARRAYLIST_DEFINE(T, int);

static int err = 0;

int int_to_string(T t, char *buf) { return snprintf(buf, 32, "%d", t); }

static void test_empty_array() {
  TEST("test_empty_array");

  T *array = al_empty_T();

  assert(array != NULL);
  assert(al_length(array) == 0);
  assert(al_capacity(array) == ARRAYLIST_INIT_CAPACITY);

  assert(al_free(array));
  PASS();
}

static void test_new_array() {
  TEST("test_new_array");

  T *array = al_empty_T();
  assert(al_length(array) == 0);
  assert(al_free(array));

  array = al_create_T(0);
  assert(al_length(array) == 0);
  assert(al_capacity(array) >= ARRAYLIST_INIT_CAPACITY);
  assert(al_free(array));

  array = al_create_T(ARRAYLIST_INIT_CAPACITY);
  assert(al_length(array) == 0);
  assert(al_capacity(array) >= ARRAYLIST_INIT_CAPACITY);
  assert(al_free(array));

  array = al_create_T(44);
  assert(al_length(array) == 0);
  assert(al_capacity(array) == 44);
  assert(al_free(array));

  PASS();
}

static void test_push_basic() {
  TEST("test_push_basic");

  T *array = al_empty_T();

  al_push_T(&array, 1);
  assert(al_length(array) == 1);
  assert(array[0] == 1);

  al_push_T(&array, 2);
  assert(al_length(array) == 2);
  assert(array[1] == 2);

  al_push_T(&array, 3);
  assert(al_length(array) == 3);
  assert(array[2] == 3);

  assert(al_free(array));
  PASS();
}

static void test_push_capacity_growth() {
  TEST("test_push_capacity_growth");

  T *array = al_empty_T();

  for (size_t i = 0; i < ARRAYLIST_INIT_CAPACITY; i++) {
    al_push_T(&array, i);
    assert(al_length(array) == i + 1);
    assert(array[i] == (int)i);
  }

  size_t original_capacity = al_capacity(array);
  for (size_t i = ARRAYLIST_INIT_CAPACITY; i < ARRAYLIST_INIT_CAPACITY + 10; i++) {
    al_push_T(&array, i);
    assert(al_length(array) == i + 1);
    assert(array[i] == (int)i);
    assert(al_capacity(array) >= original_capacity);
  }

  assert(al_free(array));
  PASS();
}

static void test_remove_by_value_first_occurrence() {
  TEST("test_remove_by_value_first_occurrence");

  T *array = al_empty_T();

  al_push_T(&array, 1);
  al_push_T(&array, 2);
  al_push_T(&array, 1);
  al_push_T(&array, 3);
  al_push_T(&array, 1);

  assert(al_length(array) == 5);

  al_rm_T(array, 1, NULL, &err);
  assert(err == ARRAYLIST_OK);
  assert(al_length(array) == 4);
  assert(array[al_length(array)] == 0);

  assert(array[0] == 2);
  assert(array[1] == 1);
  assert(array[2] == 3);
  assert(array[3] == 1);

  PASS();
  assert(al_free(array));
}

static void test_remove_nonexistent_value() {
  TEST("test_remove_nonexistent_value");

  T *array = al_empty_T();

  al_push_T(&array, 1);
  assert(al_length(array) == 1);

  assert(al_rm_T(array, 999, NULL, &err) == ARRAYLIST_TYPEFAIL(int));
  assert(err == ARRAYLIST_FAIL);

  assert(al_length(array) == 1);
  assert(array[0] == 1);

  assert(al_free(array));
  PASS();
}

static void test_remove_more_occurrences() {
  TEST("test_remove_all_occurrences");

  T *array = al_empty_T();

  al_push_T(&array, 5);
  al_push_T(&array, 3);
  al_push_T(&array, 5);
  al_push_T(&array, 7);
  al_push_T(&array, 5);

  assert(al_length(array) == 5);

  al_rm_T(array, 5, NULL, &err);
  assert(err == ARRAYLIST_OK);
  al_rm_T(array, 5, NULL, &err);
  assert(err == ARRAYLIST_OK);

  assert(al_length(array) == 3);
  assert(array[0] == 3);
  assert(array[1] == 7);
  assert(array[2] == 5);

  assert(al_free(array));
  PASS();
}

static void test_iremove_basic() {
  TEST("test_iremove_basic");

  T *array = al_empty_T();

  al_push_T(&array, 1);
  al_push_T(&array, 2);
  al_push_T(&array, 3);
  al_push_T(&array, 4);
  al_push_T(&array, 5);

  assert(al_length(array) == 5);

  // Remove element at index 2 (value 3)
  al_rmat_T(array, 2, &err);
  assert(err == ARRAYLIST_OK);

  assert(al_length(array) == 4);
  assert(array[2] == 4); // Element shifted from index 3

  assert(al_free(array));
  PASS();
}

static void test_iremove_first_and_last() {
  TEST("test_iremove_first_and_last");

  T *array = al_empty_T();

  al_push_T(&array, 10);
  al_push_T(&array, 20);
  al_push_T(&array, 30);
  al_push_T(&array, 40);
  al_push_T(&array, 50);

  assert(al_length(array) == 5);

  al_rmat_T(array, 0, &err);
  assert(err == ARRAYLIST_OK);
  assert(al_length(array) == 4);
  assert(array[0] == 20);

  al_rmat_T(array, 3, &err);
  assert(err == ARRAYLIST_OK);
  assert(al_length(array) == 3);
  assert(array[2] == 40);

  al_rmat_T(array, 1, &err);
  assert(err == ARRAYLIST_OK);
  assert(al_length(array) == 2);

  assert(al_free(array));
  PASS();
}

static void test_iremove_empty_array() {
  TEST("test_iremove_empty_array");

  T *array = al_empty_T();
  assert(al_rm_T(array, 0, NULL, &err) == ARRAYLIST_TYPEFAIL(int));
  assert(err == ARRAYLIST_FAIL);
  assert(al_rm_T(array, 10, NULL, &err) == ARRAYLIST_TYPEFAIL(int));
  assert(err == ARRAYLIST_FAIL);
  assert(al_rm_T(array, -10, NULL, &err) == ARRAYLIST_TYPEFAIL(int));
  assert(err == ARRAYLIST_FAIL);

  assert(al_free(array));
  PASS();
}

static void test_iremove_middle_element() {
  TEST("test_iremove_middle_element");

  T *array = al_empty_T();

  al_push_T(&array, 100);
  al_push_T(&array, 200);
  al_push_T(&array, 300);
  al_push_T(&array, 400);
  al_push_T(&array, 500);

  assert(al_length(array) == 5);

  al_rmat_T(array, 2, &err);
  assert(err == ARRAYLIST_OK);

  assert(al_length(array) == 4);
  assert(array[1] == 200);
  assert(array[2] == 400); // Was at index 3

  assert(al_free(array));
  PASS();
}

static void test_push_remove_same_value() {
  TEST("test_push_remove_same_value");

  T *array = al_empty_T();

  al_push_T(&array, 10);
  assert(al_length(array) == 1);
  assert(al_rm_T(array, 10, NULL, &err));
  assert(err == ARRAYLIST_OK);
  assert(al_length(array) == 0);

  al_push_T(&array, 10);
  assert(al_length(array) == 1);
  assert(al_rm_T(array, 10, NULL, &err));
  assert(err == ARRAYLIST_OK);
  assert(al_length(array) == 0);

  assert(al_free(array));
  PASS();
}

static void test_push_remove_T() {
  TEST("test_push_remove_T");

  T *array = al_empty_T();

  al_push_T(&array, 1);
  al_push_T(&array, 2);
  al_push_T(&array, 3);

  assert(al_length(array) == 3);

  // Remove middle value
  al_rm_T(array, 2, NULL, &err);
  assert(err == ARRAYLIST_OK);
  assert(al_length(array) == 2);
  assert(array[0] == 1);
  assert(array[1] == 3);

  // Insert another value
  al_push_T(&array, 4);
  assert(al_length(array) == 3);
  assert(array[1] == 3);
  assert(array[2] == 4);

  assert(al_free(array));
  PASS();
}

static void test_capacity_boundary() {
  TEST("test_capacity_boundary");

  T *array = al_empty_T();

  // Insert many elements to near capacity
  for (size_t i = 0; i < ARRAYLIST_INIT_CAPACITY - 1; i++) {
    al_push_T(&array, i);
  }

  assert(al_length(array) == ARRAYLIST_INIT_CAPACITY - 1);
  assert(al_capacity(array) >= ARRAYLIST_INIT_CAPACITY);

  // Insert one more to trigger growth
  al_push_T(&array, ARRAYLIST_INIT_CAPACITY - 1);

  assert(al_length(array) == ARRAYLIST_INIT_CAPACITY);
  assert(al_capacity(array) >= ARRAYLIST_INIT_CAPACITY);

  assert(al_free(array));
  PASS();
}

static void test_remove_at_boundary() {
  TEST("test_remove_at_boundary");

  T *array = al_empty_T();

  for (size_t i = 1; i <= 5; i++) {
    al_push_T(&array, i);
  }
  assert(al_length(array) == 5);

  // Remove last element
  al_rm_T(array, 5, NULL, &err);
  assert(err == ARRAYLIST_OK);
  assert(al_length(array) == 4);

  // Remove new last element
  al_rm_T(array, 4, NULL, &err);
  assert(err == ARRAYLIST_OK);
  assert(al_length(array) == 3);

  assert(al_free(array));
  PASS();
}

static void test_iremove_out_of_bounds() {
  TEST("test_iremove_out_of_bounds");

  T *array = al_empty_T();

  for (size_t i = 0; i < 10; i++) {
    al_push_T(&array, i);
  }
  assert(al_length(array) == 10);

  assert(al_rmat_T(array, -1, &err) == ARRAYLIST_TYPEFAIL(int));
  assert(err == ARRAYLIST_FAIL);
  assert(al_length(array) == 10); // Should still be 10

  assert(al_rmat_T(array, 99, &err) == ARRAYLIST_TYPEFAIL(int));
  assert(err == ARRAYLIST_FAIL);
  assert(al_length(array) == 10); // Should still be 10

  assert(al_free(array));
  PASS();
}

static void test_remove_first_occurrence_edge_case() {
  TEST("test_remove_first_occurrence_edge_case");

  T *array = al_empty_T();

  // All elements are the same value
  for (size_t i = 0; i < 5; i++) {
    al_push_T(&array, 42);
  }

  assert(al_length(array) == 5);

  // Remove should only remove first occurrence
  al_rm_T(array, 42, NULL, &err);
  assert(err == ARRAYLIST_OK);

  assert(al_length(array) == 4);
  assert(array[0] == 42); // Still has 42 at index 0 (was the second original)

  // Remove again - should still be first remaining occurrence
  al_rm_T(array, 42, NULL, &err);
  assert(err == ARRAYLIST_OK);
  assert(al_length(array) == 3);

  assert(al_free(array));
  PASS();
}

static void test_mixed_operations() {
  TEST("test_mixed_operations");

  T *array = al_empty_T();

  al_push_T(&array, 10);
  al_push_T(&array, 20);
  al_push_T(&array, 30);
  al_push_T(&array, 40);

  assert(al_length(array) == 4);

  // Remove middle value
  al_rm_T(array, 30, NULL, &err);
  assert(err == ARRAYLIST_OK);
  assert(al_length(array) == 3);

  // Insert new value
  al_push_T(&array, 99);
  assert(al_length(array) == 4);

  // Remove first value
  al_rmat_T(array, 0, &err);
  assert(err == ARRAYLIST_OK);
  assert(al_length(array) == 3);

  // Remove last value
  al_rmat_T(array, al_length(array) - 1, &err);
  assert(err == ARRAYLIST_OK);
  assert(al_length(array) == 2);

  assert(al_free(array));
  PASS();
}

static void test_empty_value_removal() {
  TEST("test_empty_value_removal");

  T *array = al_empty_T();

  al_push_T(&array, 0);
  al_push_T(&array, 1);
  al_push_T(&array, 2);

  assert(al_length(array) == 3);

  // Remove 0 (valid integer value, not empty array)
  al_rm_T(array, 0, NULL, &err);
  assert(err == ARRAYLIST_OK);
  assert(al_length(array) == 2);
  assert(array[0] == 1);
  assert(array[1] == 2);

  assert(al_free(array));
  PASS();
}

static void test_negative_value_removal() {
  TEST("test_negative_value_removal");

  T *array = al_empty_T();

  al_push_T(&array, -100);
  al_push_T(&array, 0);
  al_push_T(&array, 100);

  assert(al_length(array) == 3);

  // Remove negative value
  al_rm_T(array, -100, NULL, &err);
  assert(err == ARRAYLIST_OK);
  assert(al_length(array) == 2);
  assert(array[0] == 0);
  assert(array[1] == 100);

  assert(al_free(array));
  PASS();
}

static void test_large_number_of_items() {
  TEST("test_large_number_of_items");

  T *array = al_empty_T();

  for (size_t i = 0; i < 1000; i++) {
    al_push_T(&array, i);
  }

  assert(al_length(array) == 1000);

  al_rm_T(array, 500, NULL, &err);
  assert(err == ARRAYLIST_OK);
  assert(al_length(array) == 999);
  assert(array[500] == 501);

  al_rmat_T(array, 100, &err);
  assert(err == ARRAYLIST_OK);
  assert(al_length(array) == 998);

  assert(al_free(array));
  PASS();
}

static void test_remove_then_push_same() {
  TEST("test_remove_then_push_same");

  T *array = al_empty_T();

  al_push_T(&array, 5);
  assert(al_length(array) == 1);

  al_rm_T(array, 5, NULL, &err);
  assert(err == ARRAYLIST_OK);
  assert(al_length(array) == 0);

  // Insert same value again
  al_push_T(&array, 5);
  assert(al_length(array) == 1);
  assert(array[0] == 5);

  // Remove again - should be empty
  al_rm_T(array, 5, NULL, &err);
  assert(err == ARRAYLIST_OK);
  assert(al_length(array) == 0);

  assert(al_free(array));
  PASS();
}

static void test_print_empty_array() {
  TEST("test_print_empty_array");

  T *array = al_empty_T();

#ifdef ARRAYLIST_TEST_LOG
  printf("Empty array: ");
  al_print_T(array);
#endif
  assert(al_length(array) == 0);

  assert(al_free(array));
  PASS();
}

static void test_print_single_element() {
  TEST("test_print_single_element");

  T *array = al_empty_T();
  al_push_T(&array, 42);

#ifdef ARRAYLIST_TEST_LOG
  printf("Single element array: ");
  al_print_T(array);
#endif

  assert(al_length(array) == 1);

  assert(al_free(array));
  PASS();
}

static void test_all_functions_used() {
  TEST("test_all_functions_used");

  T *array = al_empty_T();
  assert(al_length(array) == 0);
  assert(al_capacity(array) == ARRAYLIST_INIT_CAPACITY);

  T *array2 = al_create_T(0);
  assert(al_length(array2) == 0);
  assert(al_capacity(array2) == ARRAYLIST_INIT_CAPACITY);

  al_push_T(&array, 99);
  assert(al_length(array) == 1);
  al_rm_T(array, 99, NULL, &err);
  assert(err == ARRAYLIST_OK);
  assert(al_length(array) == 0);

  assert(al_push_T(&array, 1));
  assert(al_push_T(&array, 2));
  assert(al_push_T(&array, 3));
  assert(al_length(array) == 3);
  assert(al_rmat_T(array, 1, &err));
  assert(err == ARRAYLIST_OK);
  assert(al_length(array) == 2);

  assert(al_free(array));
  assert(al_free(array2));
  PASS();
}

static void test_new_exceed_maximum_capacity() {
  TEST("test_new_exceed_maximum_capacity");

  T *array = al_create_T(alH_maxcap(int));
  assert(array == NULL);

  PASS();
}

static void test_create_large_number() {
  TEST("test_create_large_number");

  T *array = al_create_T(alH_maxcap(int) - 1);
  assert(!array);
  assert(!al_free(array));

  PASS();
}

static void test_nullptr_guard() {
  TEST("test_nullptr_guard");

  assert(al_length(NULL) == ARRAYLIST_SIZEFAIL);
  assert(al_capacity(NULL) == ARRAYLIST_SIZEFAIL);

  PASS();
}
static void test_insert_start() {
  TEST("test_insert_start");

  T *array = al_empty_T();

  assert(al_push_T(&array, 100));
  assert(al_push_T(&array, 200));
  assert(al_push_T(&array, 300));
  assert(al_push_T(&array, 400));

  assert(al_length(array) == 4);

  assert(al_insert_T(&array, 0, 1000));
  assert(al_length(array) == 5);
  assert(array[0] == 1000);
  assert(array[1] == 100);

  assert(al_insert_T(&array, 0, 2000));
  assert(al_length(array) == 6);
  assert(array[0] == 2000);
  assert(array[1] == 1000);
  assert(array[2] == 100);

  assert(al_insert_T(&array, 0, 3000));
  assert(al_insert_T(&array, 0, 4000));
  assert(al_insert_T(&array, 0, 5000));
  assert(array[0] == 5000);
  assert(array[1] == 4000);
  assert(array[2] == 3000);
  assert(al_length(array) == 9);

  assert(al_free(array));
  PASS();
}

static void test_insert_end() {
  TEST("test_insert_end");

  T *array = al_empty_T();

  assert(al_push_T(&array, 100));
  assert(al_push_T(&array, 200));
  assert(al_push_T(&array, 300));
  assert(al_push_T(&array, 400));

  assert(al_length(array) == 4);

  assert(al_insert_T(&array, al_length(array), 1000));
  assert(al_length(array) == 5);
  assert(array[0] == 100);
  assert(array[1] == 200);
  assert(array[2] == 300);
  assert(array[3] == 400);
  assert(array[4] == 1000);

  assert(al_insert_T(&array, al_length(array), 2000));
  assert(al_length(array) == 6);
  assert(array[4] == 1000);
  assert(array[5] == 2000);

  assert(al_insert_T(&array, al_length(array), 3000));
  assert(al_insert_T(&array, al_length(array), 4000));
  assert(al_insert_T(&array, al_length(array), 5000));
  assert(array[6] == 3000);
  assert(array[7] == 4000);
  assert(array[8] == 5000);
  assert(al_length(array) == 9);

  assert(al_free(array));
  PASS();
}

static void test_insert_middle() {
  TEST("test_insert_middle");

  T *array = al_empty_T();

  assert(al_push_T(&array, 100));
  assert(al_push_T(&array, 200));
  assert(al_push_T(&array, 300));
  assert(al_push_T(&array, 400));

  assert(al_length(array) == 4);

  assert(al_insert_T(&array, 2, 1000));
  assert(al_length(array) == 5);
  assert(array[0] == 100);
  assert(array[1] == 200);
  assert(array[2] == 1000);
  assert(array[3] == 300);
  assert(array[4] == 400);

  assert(al_insert_T(&array, 3, 2000));
  assert(al_length(array) == 6);
  assert(array[0] == 100);
  assert(array[1] == 200);
  assert(array[2] == 1000);
  assert(array[3] == 2000);
  assert(array[4] == 300);
  assert(array[5] == 400);

  assert(al_insert_T(&array, al_length(array), 3000));
  assert(al_insert_T(&array, al_length(array), 4000));
  assert(al_insert_T(&array, al_length(array), 5000));
  assert(al_length(array) == 9);
  assert(array[6] == 3000);
  assert(array[7] == 4000);
  assert(array[8] == 5000);

  assert(al_insert_T(&array, 0, 6000));
  assert(al_insert_T(&array, 1, 7000));
  assert(al_length(array) == 11);
  assert(array[0] == 6000);
  assert(array[1] == 7000);

  assert(al_free(array));
  PASS();
}

static void test_insert_fail() {
  TEST("test_insert_fail");

  T *array = al_empty_T();

  assert(al_push_T(&array, 100));
  assert(al_push_T(&array, 200));
  assert(al_push_T(&array, 300));
  assert(al_push_T(&array, 400));

  assert(al_length(array) == 4);

  assert(al_insert_T(&array, 999, 0) == ARRAYLIST_FAIL);
  assert(al_length(array) == 4);
  assert(array[0] == 100);
  assert(array[1] == 200);
  assert(array[2] == 300);
  assert(array[3] == 400);

  assert(al_insert_T(NULL, 0, 0) == ARRAYLIST_FAIL);
  assert(al_length(array) == 4);

  T *nullarray = NULL;
  assert(al_insert_T(&nullarray, 0, 0) == ARRAYLIST_FAIL);

  assert(al_free(array));
  PASS();
}

static void test_remove_all() {
  TEST("test_remove_all");

  T *array = al_empty_T();

  assert(al_push_T(&array, 100));
  assert(al_push_T(&array, 88888888));
  assert(al_push_T(&array, 200));
  assert(al_push_T(&array, 88888888));
  assert(al_push_T(&array, 300));
  assert(al_push_T(&array, 88888888));
  assert(al_push_T(&array, 400));
  assert(al_push_T(&array, 88888888));

  assert(al_length(array) == 8);
  assert(al_rmall_T(array, 88888888, NULL) == 4);
  assert(al_length(array) == 4);

  assert(al_rmall_T(array, 100, NULL) == 1);
  assert(al_length(array) == 3);
  assert(al_rmall_T(array, 200, NULL) == 1);
  assert(al_length(array) == 2);
  assert(al_rmall_T(array, 300, NULL) == 1);
  assert(al_length(array) == 1);
  assert(al_rmall_T(array, 400, NULL) == 1);
  assert(al_length(array) == 0);

  assert(al_push_T(&array, 666666));
  assert(al_push_T(&array, 88888888));
  assert(al_push_T(&array, 666666));
  assert(al_push_T(&array, 88888888));
  assert(al_push_T(&array, 666666));
  assert(al_push_T(&array, 88888888));
  assert(al_push_T(&array, 666666));
  assert(al_push_T(&array, 88888888));
  assert(al_length(array) == 8);

  assert(al_rmall_T(array, 0, NULL) == 0);
  assert(al_length(array) == 8);

  assert(al_rmall_T(array, 666666, NULL) == 4);
  assert(al_length(array) == 4);
  assert(al_rmall_T(array, 88888888, NULL) == 4);
  assert(al_length(array) == 0);

  assert(al_free(array));
  PASS();
}

static void test_remove_all_same() {
  TEST("test_remove_all_same");

  T *array = al_empty_T();
  size_t orig_len = 14;
  assert(al_push_T(&array, 8));
  assert(al_push_T(&array, 8));
  assert(al_push_T(&array, 8));
  assert(al_push_T(&array, 8));
  assert(al_push_T(&array, 8));
  assert(al_push_T(&array, 8));
  assert(al_push_T(&array, 8));
  assert(al_push_T(&array, 8));
  assert(al_push_T(&array, 8));
  assert(al_push_T(&array, 8));
  assert(al_push_T(&array, 8));
  assert(al_push_T(&array, 8));
  assert(al_push_T(&array, 8));
  assert(al_push_T(&array, 8));
  assert(al_length(array) == orig_len);

  al_rmall_T(array, 8, NULL);
  assert(al_length(array) == 0);

  for (size_t i = 0; i < orig_len; i++) {
    assert(array[i] == 0);
  }

#ifdef ARRAYLIST_TEST_LOG
  puts("");
  for (size_t i = al_length(array); i < al_capacity(array); i++) {
    printf("array[%zu]: %d\n", i, array[i]);
  }
#endif

  assert(al_free(array));
  PASS();
}

static void test_remove_all_alternating() {
  TEST("test_remove_all_alternating");

  // {8, 8, 1, 8, 8, 8, 2, 8}
  T *array = al_empty_T();
  assert(al_push_T(&array, 8));
  assert(al_push_T(&array, 8));
  assert(al_push_T(&array, 1));
  assert(al_push_T(&array, 8));
  assert(al_push_T(&array, 8));
  assert(al_push_T(&array, 2));
  assert(al_push_T(&array, 8));
  assert(al_length(array) == 7);

  al_rmall_T(array, 8, NULL);
  assert(al_length(array) == 2);

#ifdef ARRAYLIST_TEST_LOG
  puts("");
  for (size_t i = 0; i < al_length(array); i++) {
    printf("array[%zu]: %d\n", i, array[i]);
  }
#endif

  assert(al_free(array));
  PASS();
}

static void test_grow_basic() {
  TEST("test_grow_generic");

  T *array = al_empty_T();
  for (size_t i = 0; i < ARRAYLIST_INIT_CAPACITY; i++) {
    al_push_T(&array, 90);
  }
  assert(al_length(array) == ARRAYLIST_INIT_CAPACITY);
  assert(al_capacity(array) == ARRAYLIST_INIT_CAPACITY);

  al_push_T(&array, 91);
  assert(al_length(array) == ARRAYLIST_INIT_CAPACITY + 1);
  assert(al_capacity(array) == ARRAYLIST_GROWTH_FACTOR * ARRAYLIST_INIT_CAPACITY);

  size_t j;
  for (j = 0; j < ARRAYLIST_INIT_CAPACITY; j++) {
    assert(array[j] == 90);
  }
  assert(array[j] == 91);

// #define ARRAYLIST_TEST_LOG()
#ifdef ARRAYLIST_TEST_LOG
  puts("");
  for (size_t i = 0; i < al_length(array); i++) {
    printf("array[%zu]: %d\n", i, array[i]);
  }
#endif

  assert(al_free(array));
  PASS();
}

static void test_grow_manual() {
  TEST("test_grow_manual");

  T *array = al_empty_T();
  assert(al_length(array) == 0);
  assert(al_capacity(array) == ARRAYLIST_INIT_CAPACITY);

  assert(al_grow_T(&array));
  assert(al_length(array) == 0);
  assert(al_capacity(array) == ARRAYLIST_GROWTH_FACTOR * ARRAYLIST_INIT_CAPACITY);

  assert(al_grow_T(&array));
  assert(al_length(array) == 0);
  assert(al_capacity(array) == 2 * ARRAYLIST_GROWTH_FACTOR * ARRAYLIST_INIT_CAPACITY);

  assert(al_grow_T(&array));
  assert(al_length(array) == 0);
  assert(al_capacity(array) == 4 * ARRAYLIST_GROWTH_FACTOR * ARRAYLIST_INIT_CAPACITY);

  assert(al_grow_T(NULL) == ARRAYLIST_FAIL);

  assert(al_free(array));
  PASS();
}

static void test_resize_basic() {
  TEST("test_resize_basic");

  T *array = al_empty_T();
  assert(al_length(array) == 0);
  assert(al_capacity(array) == ARRAYLIST_INIT_CAPACITY);

  assert(al_resize_T(&array, 10));
  assert(al_length(array) == 0);
  assert(al_capacity(array) == 10);

  assert(al_resize_T(&array, 100));
  assert(al_length(array) == 0);
  assert(al_capacity(array) == 100);

  for (size_t i = 0; i < 100; i++) {
    assert(al_push_T(&array, 7));
  }

  assert(al_length(array) == 100);
  assert(al_capacity(array) == 100);

  assert(al_resize_T(&array, 50));
  assert(al_length(array) == 50);
  assert(al_capacity(array) == 50);

  assert(al_resize_T(&array, 50));
  assert(al_length(array) == 50);
  assert(al_capacity(array) == 50);

  assert(al_free(array));
  PASS();
}

static void test_resize_edge_cases() {
  TEST("test_resize_edge_cases");

  T *arr = al_empty_T();
  assert(al_length(arr) == 0);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_resize_T(&arr, -1) == ARRAYLIST_FAIL);
  assert(al_length(arr) == 0);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_resize_T(&arr, alH_maxcap(int)) == ARRAYLIST_FAIL);
  assert(al_length(arr) == 0);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_resize_T(NULL, alH_maxcap(int)) == ARRAYLIST_FAIL);
  assert(al_length(arr) == 0);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  T *nullarr = NULL;
  assert(al_resize_T(&nullarr, alH_maxcap(int)) == ARRAYLIST_FAIL);
  assert(al_length(arr) == 0);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_resize_T(&arr, 0));
  assert(al_length(arr) == 0);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_resize_T(&arr, 1));
  assert(al_length(arr) == 0);
  assert(al_capacity(arr) == 1);

  assert(al_push_T(&arr, 100));
  assert(al_push_T(&arr, 101));
  assert(al_push_T(&arr, 102));
  assert(al_length(arr) == 3);

  assert(al_capacity(arr) == 1 * 2 * 2);

  assert(al_resize_T(&arr, 0));
  assert(al_length(arr) == 3);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_push_T(&arr, 100));
  assert(al_push_T(&arr, 101));
  assert(al_push_T(&arr, 102));
  assert(al_length(arr) == 6);

  assert(al_free(arr));
  PASS();
}

static void test_clear() {
  TEST("test_clear");

  T *arr = al_empty_T();
  assert(al_length(arr) == 0);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  for (size_t i = 0; i < 100; i++) {
    assert(al_push_T(&arr, 100));
  }
  assert(al_length(arr) == 100);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY * 2 * 2);

  assert(al_clear_T(arr));
  assert(al_length(arr) == 0);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY * 2 * 2);

  for (size_t i = 0; i < al_capacity(arr); i++) {
    assert(arr[i] == 0);
  }

  assert(al_free(arr));
  PASS();
}

static T reverse_cmp(T a, T b) { return (a != b) ? 0 : 1; }

static void test_contains() {
  TEST("test_contains");

  T *arr = al_empty_T();
  assert(al_length(arr) == 0);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_push_T(&arr, 100));
  assert(al_push_T(&arr, 101));
  assert(al_push_T(&arr, 102));
  assert(al_push_T(&arr, 103));

  assert(al_length(arr) == 4);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_contains_T(arr, 100, NULL) == 0);
  assert(al_contains_T(arr, 101, NULL) == 1);
  assert(al_contains_T(arr, 102, NULL) == 2);
  assert(al_contains_T(arr, 103, NULL) == 3);

  assert(al_contains_T(arr, 0, NULL) == ARRAYLIST_SIZEFAIL);
  assert(al_contains_T(arr, 1, NULL) == ARRAYLIST_SIZEFAIL);
  assert(al_contains_T(arr, 2, NULL) == ARRAYLIST_SIZEFAIL);

  assert(al_contains_T(arr, 0, reverse_cmp) == 0);
  assert(al_contains_T(arr, 1, reverse_cmp) == 0);
  assert(al_contains_T(arr, 2, reverse_cmp) == 0);

  // skips `100` and returns on the first different item
  assert(al_contains_T(arr, 100, reverse_cmp) == 1);

  assert(al_free(arr));
  PASS();
}

static void test_copy() {
  TEST("test_copy");

  T *arr = al_empty_T();
  assert(al_length(arr) == 0);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_push_T(&arr, 100));
  assert(al_push_T(&arr, 101));
  assert(al_push_T(&arr, 102));
  assert(al_push_T(&arr, 103));

  assert(arr[0] == 100);
  assert(arr[1] == 101);
  assert(arr[2] == 102);
  assert(arr[3] == 103);

  assert(al_length(arr) == 4);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  T *arr1 = al_copy_T(arr);

  assert(al_length(arr) == 4);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  T *empty = al_empty_T(), *emptycopy = al_copy_T(empty);
  assert(al_length(emptycopy) == 0);
  assert(al_capacity(emptycopy) == ARRAYLIST_INIT_CAPACITY);

  assert(arr1[0] == 100);
  assert(arr1[1] == 101);
  assert(arr1[2] == 102);
  assert(arr1[3] == 103);

  assert(al_free(arr));
  assert(al_free(arr1));
  assert(al_free(empty));
  assert(al_free(emptycopy));
  PASS();
}

static void test_swap() {
  TEST("test_swap");

  T *arr = al_empty_T();
  assert(al_length(arr) == 0);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_push_T(&arr, 100));
  assert(al_push_T(&arr, 101));
  assert(al_push_T(&arr, 102));
  assert(al_push_T(&arr, 103));

  assert(arr[0] == 100);
  assert(arr[1] == 101);
  assert(arr[2] == 102);
  assert(arr[3] == 103);

  assert(al_length(arr) == 4);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_swap_T(arr, 3, 0));

  assert(arr[0] == 103);
  assert(arr[1] == 101);
  assert(arr[2] == 102);
  assert(arr[3] == 100);
  assert(al_length(arr) == 4);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_swap_T(arr, 0, 3));
  assert(arr[0] == 100);
  assert(arr[1] == 101);
  assert(arr[2] == 102);
  assert(arr[3] == 103);
  assert(al_length(arr) == 4);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_swap_T(arr, 1, 2));
  assert(arr[0] == 100);
  assert(arr[1] == 102);
  assert(arr[2] == 101);
  assert(arr[3] == 103);
  assert(al_length(arr) == 4);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_swap_T(arr, 2, 0));
  assert(arr[0] == 101);
  assert(arr[1] == 102);
  assert(arr[2] == 100);
  assert(arr[3] == 103);
  assert(al_length(arr) == 4);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_swap_T(arr, al_length(arr), 103) == ARRAYLIST_FAIL);
  assert(al_swap_T(arr, 0, al_length(arr)) == ARRAYLIST_FAIL);

  assert(al_free(arr));
  PASS();
}

int main() {
  puts("=== Running ArrayList Tests for integer type ===\n");

  test_empty_array();
  test_new_array();
  test_push_basic();
  test_push_capacity_growth();
  test_remove_by_value_first_occurrence();
  test_remove_nonexistent_value();
  test_remove_more_occurrences();
  test_iremove_basic();
  test_iremove_first_and_last();
  test_iremove_empty_array();
  test_iremove_middle_element();
  test_push_remove_same_value();
  test_push_remove_T();
  test_capacity_boundary();
  test_remove_at_boundary();
  test_iremove_out_of_bounds();
  test_remove_first_occurrence_edge_case();
  test_mixed_operations();
  test_empty_value_removal();
  test_negative_value_removal();
  test_large_number_of_items();
  test_remove_then_push_same();
  test_print_empty_array();
  test_print_single_element();
  test_all_functions_used();
  test_new_exceed_maximum_capacity();
  test_create_large_number();
  test_nullptr_guard();
  test_insert_start();
  test_insert_end();
  test_insert_fail();
  test_insert_middle();
  test_remove_all();
  test_remove_all_same();
  test_remove_all_alternating();
  test_grow_basic();
  test_grow_manual();
  test_resize_basic();
  test_resize_edge_cases();
  test_clear();
  test_contains();
  test_copy();
  test_swap();

  puts("\n=== All Tests Completed for interger type ===");

  return 0;
}
