/*
 * test_person.c
 *
 * Test cases for a custom `Person` struct type.
 * Written with the help of a coding agent running locally.
 */

#define FCL_ARRAYLIST_IMPL
#include "../../arraylist.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST(name)                                                             \
  printf("Running %s... ", #name);                                             \
  fflush(stdout);
#define PASS() printf(" > PASSED\n")

typedef struct person_t {
  const char *name, *surname;
  char id[9];
  int age;
  float salary;
} Person;

typedef Person T;

static Person people[] = {
    (Person){"alvin", "chipmunk", "02345678", 14, 0},
    (Person){"simon", "chipmunk", "12345678", 14, 0},
    (Person){"theodore", "chipmunk", "22345678", 12, 0},
    (Person){"marin", "kitagawa", "00000001", 15, 1300},
    (Person){"flavio", "minecraft", "11945698", 12, 0},
    (Person){"mario", "mario", "34567800", 45, 1680},
    (Person){"luigi", "mario", "16780011", 43, 1890},
    (Person){"two", "birds", "22222222", 6, 0},
    (Person){"one", "stone", "11111111", 232132371, 0},
    (Person){"foo", "bar", "49234412", 0, 0},
};

ARRAYLIST_DEFINE(T, Person);

static int err = 0;

static int person_cmp(const T a, const T b) {
  return memcmp(a.id, b.id, sizeof a.id);
}

static int person_eq(const T a, const T b) { return person_cmp(a, b) == 0; }

static int person_is_zero(const T p) {
  static const char empty_id[9] = {0};
  return p.name == NULL && p.surname == NULL && p.age == 0 &&
         p.salary == 0.0f && memcmp(p.id, empty_id, sizeof p.id) == 0;
}

static T make_person(int value) {
  T p;
  memset(&p, 0, sizeof p);
  p.name = "generated";
  p.surname = "person";
  p.age = value;

  unsigned long long magnitude =
      (unsigned long long)(value < 0 ? -(long long)value : value) % 10000000ull;
  int start = 0;
  if (value < 0) {
    p.id[0] = '-';
    start = 1;
  }
  for (int i = 7; i >= start; --i) {
    p.id[i] = (char)('0' + magnitude % 10ull);
    magnitude /= 10ull;
  }
  return p;
}

int person_to_string(const T t, char *buf) {
  return snprintf(buf, 32, "%s %s, age %d", t.name, t.surname, t.age);
}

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

  al_push_T(&array, people[0]);
  assert(al_length(array) == 1);
  assert(person_eq(array[0], people[0]));

  al_push_T(&array, people[1]);
  assert(al_length(array) == 2);
  assert(person_eq(array[1], people[1]));

  al_push_T(&array, people[3]);
  assert(al_length(array) == 3);
  assert(person_eq(array[2], people[3]));

  assert(al_free(array));
  PASS();
}

static void test_push_capacity_growth() {
  TEST("test_push_capacity_growth");

  T *array = al_empty_T();

  for (size_t i = 0; i < ARRAYLIST_INIT_CAPACITY; i++) {
    T p = make_person((int)i);
    al_push_T(&array, p);
    assert(al_length(array) == i + 1);
    assert(person_eq(array[i], p));
  }

  size_t original_capacity = al_capacity(array);
  for (size_t i = ARRAYLIST_INIT_CAPACITY; i < ARRAYLIST_INIT_CAPACITY + 10; i++) {
    T p = make_person((int)i);
    al_push_T(&array, p);
    assert(al_length(array) == i + 1);
    assert(person_eq(array[i], p));
    assert(al_capacity(array) >= original_capacity);
  }

  assert(al_free(array));
  PASS();
}

static void test_remove_by_value_first_occurrence() {
  TEST("test_remove_by_value_first_occurrence");

  T *array = al_empty_T();

  al_push_T(&array, people[1]);
  al_push_T(&array, people[2]);
  al_push_T(&array, people[1]);
  al_push_T(&array, people[3]);
  al_push_T(&array, people[1]);

  assert(al_length(array) == 5);

  al_rm_T(array, people[1], NULL, &err);
  assert(al_length(array) == 4);
  assert(person_is_zero(array[al_length(array)]));

  assert(person_eq(array[0], people[2]));
  assert(person_eq(array[1], people[1]));
  assert(person_eq(array[2], people[3]));
  assert(person_eq(array[3], people[1]));

  PASS();
  assert(al_free(array));
}

static void test_remove_nonexistent_value() {
  TEST("test_remove_nonexistent_value");

  T *array = al_empty_T();

  al_push_T(&array, people[1]);
  assert(al_length(array) == 1);

  assert(person_is_zero(al_rm_T(array, (Person){}, NULL, &err)));

  assert(al_length(array) == 1);
  assert(person_eq(array[0], people[1]));

  assert(al_free(array));
  PASS();
}

static void test_remove_more_occurrences() {
  TEST("test_remove_all_occurrences");

  T *array = al_empty_T();

  al_push_T(&array, people[5]);
  al_push_T(&array, people[3]);
  al_push_T(&array, people[5]);
  al_push_T(&array, people[7]);
  al_push_T(&array, people[5]);

  assert(al_length(array) == 5);

  al_rm_T(array, people[5], NULL, &err);
  al_rm_T(array, people[5], NULL, &err);

  assert(al_length(array) == 3);
  assert(person_eq(array[0], people[3]));
  assert(person_eq(array[1], people[7]));
  assert(person_eq(array[2], people[5]));

  assert(al_free(array));
  PASS();
}

static void test_iremove_basic() {
  TEST("test_iremove_basic");

  T *array = al_empty_T();

  al_push_T(&array, people[1]);
  al_push_T(&array, people[2]);
  al_push_T(&array, people[3]);
  al_push_T(&array, people[4]);
  al_push_T(&array, people[5]);

  assert(al_length(array) == 5);

  // Remove element at index 2 (people[3])
  al_rmat_T(array, 2, &err);

  assert(al_length(array) == 4);
  assert(person_eq(array[2], people[4])); // Element shifted from index 3

  assert(al_free(array));
  PASS();
}

static void test_iremove_first_and_last() {
  TEST("test_iremove_first_and_last");

  T *array = al_empty_T();

  al_push_T(&array, people[1]);
  al_push_T(&array, people[2]);
  al_push_T(&array, people[3]);
  al_push_T(&array, people[4]);
  al_push_T(&array, people[5]);

  assert(al_length(array) == 5);

  al_rmat_T(array, 0, &err);
  assert(al_length(array) == 4);
  assert(person_eq(array[0], people[2]));

  al_rmat_T(array, 3, &err);
  assert(al_length(array) == 3);
  assert(person_eq(array[2], people[4]));

  al_rmat_T(array, 1, &err);
  assert(al_length(array) == 2);

  assert(al_free(array));
  PASS();
}

static void test_iremove_empty_array() {
  TEST("test_iremove_empty_array");

  T *array = al_empty_T();
  assert(person_is_zero(al_rm_T(array, people[0], NULL, &err)));
  assert(person_is_zero(al_rm_T(array, (Person){.name = "zzz"}, NULL, &err)));
  assert(person_is_zero(al_rm_T(array, (Person){.name = "lll"}, NULL, &err)));

  assert(al_free(array));
  PASS();
}

static void test_iremove_middle_element() {
  TEST("test_iremove_middle_element");

  T *array = al_empty_T();

  al_push_T(&array, people[1]);
  al_push_T(&array, people[2]);
  al_push_T(&array, people[3]);
  al_push_T(&array, people[4]);
  al_push_T(&array, people[5]);

  assert(al_length(array) == 5);

  al_rmat_T(array, 2, &err);

  assert(al_length(array) == 4);
  assert(person_eq(array[1], people[2]));
  assert(person_eq(array[2], people[4])); // Was at index 3

  assert(al_free(array));
  PASS();
}

static void test_push_remove_same_value() {
  TEST("test_push_remove_same_value");

  T *array = al_empty_T();
  T p = make_person(10);

  al_push_T(&array, p);
  assert(al_length(array) == 1);
  assert(person_eq(al_rm_T(array, p, NULL, &err), p));
  assert(al_length(array) == 0);

  al_push_T(&array, p);
  assert(al_length(array) == 1);
  assert(person_eq(al_rm_T(array, p, NULL, &err), p));
  assert(al_length(array) == 0);

  assert(al_free(array));
  PASS();
}

static void test_push_remove_T() {
  TEST("test_push_remove_T");

  T *array = al_empty_T();
  T p1 = make_person(1);
  T p2 = make_person(2);
  T p3 = make_person(3);
  T p4 = make_person(4);

  al_push_T(&array, p1);
  al_push_T(&array, p2);
  al_push_T(&array, p3);

  assert(al_length(array) == 3);

  // Remove middle value
  al_rm_T(array, p2, NULL, &err);
  assert(al_length(array) == 2);
  assert(person_eq(array[0], p1));
  assert(person_eq(array[1], p3));

  // Insert another value
  al_push_T(&array, p4);
  assert(al_length(array) == 3);
  assert(person_eq(array[1], p3));
  assert(person_eq(array[2], p4));

  assert(al_free(array));
  PASS();
}

static void test_capacity_boundary() {
  TEST("test_capacity_boundary");

  T *array = al_empty_T();

  // Insert many elements to near capacity
  for (size_t i = 0; i < ARRAYLIST_INIT_CAPACITY - 1; i++) {
    al_push_T(&array, make_person((int)i));
  }

  assert(al_length(array) == ARRAYLIST_INIT_CAPACITY - 1);
  assert(al_capacity(array) >= ARRAYLIST_INIT_CAPACITY);

  // Insert one more to trigger growth
  al_push_T(&array, make_person(ARRAYLIST_INIT_CAPACITY - 1));

  assert(al_length(array) == ARRAYLIST_INIT_CAPACITY);
  assert(al_capacity(array) >= ARRAYLIST_INIT_CAPACITY);

  assert(al_free(array));
  PASS();
}

static void test_remove_at_boundary() {
  TEST("test_remove_at_boundary");

  T *array = al_empty_T();

  for (size_t i = 1; i <= 5; i++) {
    al_push_T(&array, make_person((int)i));
  }
  assert(al_length(array) == 5);

  // Remove last element
  al_rm_T(array, make_person(5), NULL, &err);
  assert(al_length(array) == 4);

  // Remove new last element
  al_rm_T(array, make_person(4), NULL, &err);
  assert(al_length(array) == 3);

  assert(al_free(array));
  PASS();
}

static void test_iremove_out_of_bounds() {
  TEST("test_iremove_out_of_bounds");

  T *array = al_empty_T();

  for (size_t i = 0; i < 10; i++) {
    al_push_T(&array, make_person((int)i));
  }
  assert(al_length(array) == 10);

  assert(person_is_zero(al_rmat_T(array, (size_t)-1, &err)));
  assert(al_length(array) == 10); // Should still be 10

  assert(person_is_zero(al_rmat_T(array, 99, &err)));
  assert(al_length(array) == 10); // Should still be 10

  assert(al_free(array));
  PASS();
}

static void test_remove_first_occurrence_edge_case() {
  TEST("test_remove_first_occurrence_edge_case");

  T *array = al_empty_T();
  T p = make_person(42);

  // All elements are the same value
  for (size_t i = 0; i < 5; i++) {
    al_push_T(&array, p);
  }

  assert(al_length(array) == 5);

  // Remove should only remove first occurrence
  al_rm_T(array, p, NULL, &err);

  assert(al_length(array) == 4);
  assert(person_eq(array[0], p)); // Still has `p` at index 0

  // Remove again - should still be first remaining occurrence
  al_rm_T(array, p, NULL, &err);
  assert(al_length(array) == 3);

  assert(al_free(array));
  PASS();
}

static void test_mixed_operations() {
  TEST("test_mixed_operations");

  T *array = al_empty_T();

  T p10 = make_person(10);
  T p20 = make_person(20);
  T p30 = make_person(30);
  T p40 = make_person(40);
  T p99 = make_person(99);

  al_push_T(&array, p10);
  al_push_T(&array, p20);
  al_push_T(&array, p30);
  al_push_T(&array, p40);

  assert(al_length(array) == 4);

  // Remove middle value
  al_rm_T(array, p30, NULL, &err);
  assert(al_length(array) == 3);

  // Insert new value
  al_push_T(&array, p99);
  assert(al_length(array) == 4);

  // Remove first value
  al_rmat_T(array, 0, &err);
  assert(al_length(array) == 3);

  // Remove last value
  al_rmat_T(array, al_length(array) - 1, &err);
  assert(al_length(array) == 2);

  assert(al_free(array));
  PASS();
}

static void test_empty_value_removal() {
  TEST("test_empty_value_removal");

  T *array = al_empty_T();
  T zero = ARRAYLIST_TYPEFAIL(T);

  al_push_T(&array, zero);
  al_push_T(&array, people[0]);
  al_push_T(&array, people[1]);

  assert(al_length(array) == 3);

  // Remove a zero-initialized Person (valid value, not empty array)
  al_rm_T(array, zero, NULL, &err);
  assert(al_length(array) == 2);
  assert(person_eq(array[0], people[0]));
  assert(person_eq(array[1], people[1]));

  assert(al_free(array));
  PASS();
}

static void test_negative_value_removal() {
  TEST("test_negative_value_removal");

  T *array = al_empty_T();
  T negative = make_person(-100);
  T zero = make_person(0);
  T positive = make_person(100);

  al_push_T(&array, negative);
  al_push_T(&array, zero);
  al_push_T(&array, positive);

  assert(al_length(array) == 3);

  // Remove negative value
  al_rm_T(array, negative, NULL, &err);
  assert(al_length(array) == 2);
  assert(person_eq(array[0], zero));
  assert(person_eq(array[1], positive));

  assert(al_free(array));
  PASS();
}

static void test_large_number_of_items() {
  TEST("test_large_number_of_items");

  T *array = al_empty_T();

  for (size_t i = 0; i < 1000; i++) {
    al_push_T(&array, make_person((int)i));
  }

  assert(al_length(array) == 1000);

  al_rm_T(array, make_person(500), NULL, &err);
  assert(al_length(array) == 999);
  assert(person_eq(array[500], make_person(501)));

  assert(person_eq(al_rmat_T(array, 100, &err), make_person(100)));
  assert(al_length(array) == 998);

  assert(al_free(array));
  PASS();
}

static void test_remove_then_push_same() {
  TEST("test_remove_then_push_same");

  T *array = al_empty_T();
  T p = make_person(5);

  al_push_T(&array, p);
  assert(al_length(array) == 1);

  al_rm_T(array, p, NULL, &err);
  assert(al_length(array) == 0);

  // Insert same value again
  al_push_T(&array, p);
  assert(al_length(array) == 1);
  assert(person_eq(array[0], p));

  // Remove again - should be empty
  al_rm_T(array, p, NULL, &err);
  assert(al_length(array) == 0);

  assert(al_free(array));
  PASS();
}

static void test_print_empty_array() {
  TEST("test_print_empty_array");

  T *array = al_empty_T();

#ifdef AL_TEST_LOG
  printf("Empty array: ");
  al_print_T(array, person_to_string);
#endif
  assert(al_length(array) == 0);

  assert(al_free(array));
  PASS();
}

static void test_print_single_element() {
  TEST("test_print_single_element");

  T *array = al_empty_T();
  al_push_T(&array, make_person(42));

#ifdef AL_TEST_LOG
  printf("Single element array: ");
  al_print_T(array, person_to_string);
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

  T p99 = make_person(99);
  al_push_T(&array, p99);
  assert(al_length(array) == 1);
  al_rm_T(array, p99, NULL, &err);
  assert(al_length(array) == 0);

  T p1 = make_person(1);
  T p2 = make_person(2);
  T p3 = make_person(3);
  assert(al_push_T(&array, p1));
  assert(al_push_T(&array, p2));
  assert(al_push_T(&array, p3));
  assert(al_length(array) == 3);
  assert(person_eq(al_rmat_T(array, 1, &err), p2));
  assert(al_length(array) == 2);

  assert(al_free(array));
  assert(al_free(array2));
  PASS();
}

static void test_new_exceed_maximum_capacity() {
  TEST("test_new_exceed_maximum_capacity");

  T *array = al_create_T(alH_maxcap(T));
  assert(array == NULL);

  PASS();
}

static void test_create_large_number() {
  TEST("test_create_large_number");

  T *array = al_create_T(alH_maxcap(T) - 1);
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

  T p100 = make_person(100);
  T p200 = make_person(200);
  T p300 = make_person(300);
  T p400 = make_person(400);

  assert(al_push_T(&array, p100));
  assert(al_push_T(&array, p200));
  assert(al_push_T(&array, p300));
  assert(al_push_T(&array, p400));

  assert(al_length(array) == 4);

  assert(al_insert_T(&array, 0, make_person(1000)));
  assert(al_length(array) == 5);
  assert(person_eq(array[0], make_person(1000)));
  assert(person_eq(array[1], p100));

  assert(al_insert_T(&array, 0, make_person(2000)));
  assert(al_length(array) == 6);
  assert(person_eq(array[0], make_person(2000)));
  assert(person_eq(array[1], make_person(1000)));
  assert(person_eq(array[2], p100));

  assert(al_insert_T(&array, 0, make_person(3000)));
  assert(al_insert_T(&array, 0, make_person(4000)));
  assert(al_insert_T(&array, 0, make_person(5000)));
  assert(person_eq(array[0], make_person(5000)));
  assert(person_eq(array[1], make_person(4000)));
  assert(person_eq(array[2], make_person(3000)));
  assert(al_length(array) == 9);

  assert(al_free(array));
  PASS();
}

static void test_insert_end() {
  TEST("test_insert_end");

  T *array = al_empty_T();

  T p100 = make_person(100);
  T p200 = make_person(200);
  T p300 = make_person(300);
  T p400 = make_person(400);

  assert(al_push_T(&array, p100));
  assert(al_push_T(&array, p200));
  assert(al_push_T(&array, p300));
  assert(al_push_T(&array, p400));

  assert(al_length(array) == 4);

  assert(al_insert_T(&array, al_length(array), make_person(1000)));
  assert(al_length(array) == 5);
  assert(person_eq(array[0], p100));
  assert(person_eq(array[1], p200));
  assert(person_eq(array[2], p300));
  assert(person_eq(array[3], p400));
  assert(person_eq(array[4], make_person(1000)));

  assert(al_insert_T(&array, al_length(array), make_person(2000)));
  assert(al_length(array) == 6);
  assert(person_eq(array[4], make_person(1000)));
  assert(person_eq(array[5], make_person(2000)));

  assert(al_insert_T(&array, al_length(array), make_person(3000)));
  assert(al_insert_T(&array, al_length(array), make_person(4000)));
  assert(al_insert_T(&array, al_length(array), make_person(5000)));
  assert(person_eq(array[6], make_person(3000)));
  assert(person_eq(array[7], make_person(4000)));
  assert(person_eq(array[8], make_person(5000)));
  assert(al_length(array) == 9);

  assert(al_free(array));
  PASS();
}

static void test_insert_middle() {
  TEST("test_insert_middle");

  T *array = al_empty_T();

  T p100 = make_person(100);
  T p200 = make_person(200);
  T p300 = make_person(300);
  T p400 = make_person(400);

  assert(al_push_T(&array, p100));
  assert(al_push_T(&array, p200));
  assert(al_push_T(&array, p300));
  assert(al_push_T(&array, p400));

  assert(al_length(array) == 4);

  assert(al_insert_T(&array, 2, make_person(1000)));
  assert(al_length(array) == 5);
  assert(person_eq(array[0], p100));
  assert(person_eq(array[1], p200));
  assert(person_eq(array[2], make_person(1000)));
  assert(person_eq(array[3], p300));
  assert(person_eq(array[4], p400));

  assert(al_insert_T(&array, 3, make_person(2000)));
  assert(al_length(array) == 6);
  assert(person_eq(array[0], p100));
  assert(person_eq(array[1], p200));
  assert(person_eq(array[2], make_person(1000)));
  assert(person_eq(array[3], make_person(2000)));
  assert(person_eq(array[4], p300));
  assert(person_eq(array[5], p400));

  assert(al_insert_T(&array, al_length(array), make_person(3000)));
  assert(al_insert_T(&array, al_length(array), make_person(4000)));
  assert(al_insert_T(&array, al_length(array), make_person(5000)));
  assert(al_length(array) == 9);
  assert(person_eq(array[6], make_person(3000)));
  assert(person_eq(array[7], make_person(4000)));
  assert(person_eq(array[8], make_person(5000)));

  assert(al_insert_T(&array, 0, make_person(6000)));
  assert(al_insert_T(&array, 1, make_person(7000)));
  assert(al_length(array) == 11);
  assert(person_eq(array[0], make_person(6000)));
  assert(person_eq(array[1], make_person(7000)));

  assert(al_free(array));
  PASS();
}

static void test_insert_fail() {
  TEST("test_insert_fail");

  T *array = al_empty_T();

  T p100 = make_person(100);
  T p200 = make_person(200);
  T p300 = make_person(300);
  T p400 = make_person(400);

  assert(al_push_T(&array, p100));
  assert(al_push_T(&array, p200));
  assert(al_push_T(&array, p300));
  assert(al_push_T(&array, p400));

  assert(al_length(array) == 4);

  assert(al_insert_T(&array, 999, make_person(0)) == ARRAYLIST_FAIL);
  assert(al_length(array) == 4);
  assert(person_eq(array[0], p100));
  assert(person_eq(array[1], p200));
  assert(person_eq(array[2], p300));
  assert(person_eq(array[3], p400));

  assert(al_insert_T(NULL, 0, make_person(0)) == ARRAYLIST_FAIL);
  assert(al_length(array) == 4);

  T *nullarray = NULL;
  assert(al_insert_T(&nullarray, 0, make_person(0)) == ARRAYLIST_FAIL);

  assert(al_free(array));
  PASS();
}

static void test_remove_all() {
  TEST("test_remove_all");

  T *array = al_empty_T();

  T marker = make_person(88888888);
  T p100 = make_person(100);
  T p200 = make_person(200);
  T p300 = make_person(300);
  T p400 = make_person(400);
  T repeated = make_person(666666);

  assert(al_push_T(&array, p100));
  assert(al_push_T(&array, marker));
  assert(al_push_T(&array, p200));
  assert(al_push_T(&array, marker));
  assert(al_push_T(&array, p300));
  assert(al_push_T(&array, marker));
  assert(al_push_T(&array, p400));
  assert(al_push_T(&array, marker));

  assert(al_length(array) == 8);
  assert(al_rmall_T(array, marker, NULL) == 4);
  assert(al_length(array) == 4);

  assert(al_rmall_T(array, p100, NULL) == 1);
  assert(al_length(array) == 3);
  assert(al_rmall_T(array, p200, NULL) == 1);
  assert(al_length(array) == 2);
  assert(al_rmall_T(array, p300, NULL) == 1);
  assert(al_length(array) == 1);
  assert(al_rmall_T(array, p400, NULL) == 1);
  assert(al_length(array) == 0);

  assert(al_push_T(&array, repeated));
  assert(al_push_T(&array, marker));
  assert(al_push_T(&array, repeated));
  assert(al_push_T(&array, marker));
  assert(al_push_T(&array, repeated));
  assert(al_push_T(&array, marker));
  assert(al_push_T(&array, repeated));
  assert(al_push_T(&array, marker));
  assert(al_length(array) == 8);

  assert(al_rmall_T(array, make_person(0), NULL) == 0);
  assert(al_length(array) == 8);

  assert(al_rmall_T(array, repeated, NULL) == 4);
  assert(al_length(array) == 4);
  assert(al_rmall_T(array, marker, NULL) == 4);
  assert(al_length(array) == 0);

  assert(al_free(array));
  PASS();
}

static void test_remove_all_same() {
  TEST("test_remove_all_same");

  T *array = al_empty_T();
  size_t orig_len = 14;
  T p = make_person(8);

  for (size_t i = 0; i < orig_len; i++) {
    assert(al_push_T(&array, p));
  }
  assert(al_length(array) == orig_len);

  al_rmall_T(array, p, NULL);
  assert(al_length(array) == 0);

  for (size_t i = 0; i < orig_len; i++) {
    assert(person_is_zero(array[i]));
  }

#ifdef AL_TEST_LOG
  puts("");
  for (size_t i = al_length(array); i < al_capacity(array); i++) {
    char buf[ARRAYLIST_MAXBUF];
    person_to_string(array[i], buf);
    printf("array[%zu]: %s\n", i, buf);
  }
#endif

  assert(al_free(array));
  PASS();
}

static void test_remove_all_alternating() {
  TEST("test_remove_all_alternating");

  // {8, 8, 1, 8, 8, 2, 8}
  T *array = al_empty_T();
  T p8 = make_person(8);
  T p1 = make_person(1);
  T p2 = make_person(2);

  assert(al_push_T(&array, p8));
  assert(al_push_T(&array, p8));
  assert(al_push_T(&array, p1));
  assert(al_push_T(&array, p8));
  assert(al_push_T(&array, p8));
  assert(al_push_T(&array, p2));
  assert(al_push_T(&array, p8));
  assert(al_length(array) == 7);

  al_rmall_T(array, p8, NULL);
  assert(al_length(array) == 2);
  assert(person_eq(array[0], p1));
  assert(person_eq(array[1], p2));

#ifdef AL_TEST_LOG
  puts("");
  al_print_T(array, person_to_string);
#endif

  assert(al_free(array));
  PASS();
}

static void test_grow_basic() {
  TEST("test_grow_generic");

  T *array = al_empty_T();
  T p90 = make_person(90);
  T p91 = make_person(91);

  for (size_t i = 0; i < ARRAYLIST_INIT_CAPACITY; i++) {
    al_push_T(&array, p90);
  }
  assert(al_length(array) == ARRAYLIST_INIT_CAPACITY);
  assert(al_capacity(array) == ARRAYLIST_INIT_CAPACITY);

  al_push_T(&array, p91);
  assert(al_length(array) == ARRAYLIST_INIT_CAPACITY + 1);
  assert(al_capacity(array) == ARRAYLIST_GROWTH_FACTOR * ARRAYLIST_INIT_CAPACITY);

  size_t j;
  for (j = 0; j < ARRAYLIST_INIT_CAPACITY; j++) {
    assert(person_eq(array[j], p90));
  }
  assert(person_eq(array[j], p91));

// #define AL_TEST_LOG()
#ifdef AL_TEST_LOG
  puts("");
  for (size_t i = 0; i < al_length(array); i++) {
    char buf[ARRAYLIST_MAXBUF];
    person_to_string(array[i], buf);
    printf("array[%zu]: %s\n", i, buf);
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
    assert(al_push_T(&array, make_person(7)));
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

  assert(al_resize_T(&arr, alH_maxcap(T)) == ARRAYLIST_FAIL);
  assert(al_length(arr) == 0);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_resize_T(NULL, alH_maxcap(T)) == ARRAYLIST_FAIL);
  assert(al_length(arr) == 0);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  T *nullarr = NULL;
  assert(al_resize_T(&nullarr, alH_maxcap(T)) == ARRAYLIST_FAIL);
  assert(al_length(arr) == 0);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_resize_T(&arr, 0));
  assert(al_length(arr) == 0);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_resize_T(&arr, 1));
  assert(al_length(arr) == 0);
  assert(al_capacity(arr) == 1);

  assert(al_push_T(&arr, make_person(100)));
  assert(al_push_T(&arr, make_person(101)));
  assert(al_push_T(&arr, make_person(102)));
  assert(al_length(arr) == 3);

  assert(al_capacity(arr) == 1 * 2 * 2);

  assert(al_resize_T(&arr, 0));
  assert(al_length(arr) == 3);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_push_T(&arr, make_person(100)));
  assert(al_push_T(&arr, make_person(101)));
  assert(al_push_T(&arr, make_person(102)));
  assert(al_length(arr) == 6);

  assert(al_free(arr));
  PASS();
}

static void test_clear() {
  TEST("test_clear");

  T *arr = al_empty_T();
  assert(al_length(arr) == 0);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  T p = make_person(100);
  for (size_t i = 0; i < 100; i++) {
    assert(al_push_T(&arr, p));
  }
  assert(al_length(arr) == 100);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY * 2 * 2);

  assert(al_clear_T(arr));
  assert(al_length(arr) == 0);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY * 2 * 2);

  for (size_t i = 0; i < al_capacity(arr); i++) {
    assert(person_is_zero(arr[i]));
  }

  assert(al_free(arr));
  PASS();
}

static int reverse_cmp(T a, T b) { return person_eq(a, b) ? 1 : 0; }

static void test_contains() {
  TEST("test_contains");

  T *arr = al_empty_T();
  assert(al_length(arr) == 0);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  T p100 = make_person(100);
  T p101 = make_person(101);
  T p102 = make_person(102);
  T p103 = make_person(103);

  assert(al_push_T(&arr, p100));
  assert(al_push_T(&arr, p101));
  assert(al_push_T(&arr, p102));
  assert(al_push_T(&arr, p103));

  assert(al_length(arr) == 4);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_contains_T(arr, p100, NULL) == 0);
  assert(al_contains_T(arr, p101, NULL) == 1);
  assert(al_contains_T(arr, p102, NULL) == 2);
  assert(al_contains_T(arr, p103, NULL) == 3);

  assert(al_contains_T(arr, make_person(0), NULL) == ARRAYLIST_SIZEFAIL);
  assert(al_contains_T(arr, make_person(1), NULL) == ARRAYLIST_SIZEFAIL);
  assert(al_contains_T(arr, make_person(2), NULL) == ARRAYLIST_SIZEFAIL);

  assert(al_contains_T(arr, make_person(0), reverse_cmp) == 0);
  assert(al_contains_T(arr, make_person(1), reverse_cmp) == 0);
  assert(al_contains_T(arr, make_person(2), reverse_cmp) == 0);

  // skips `p100` and returns on the first different item
  assert(al_contains_T(arr, p100, reverse_cmp) == 1);

  assert(al_free(arr));
  PASS();
}

static void test_copy() {
  TEST("test_copy");

  T *arr = al_empty_T();
  assert(al_length(arr) == 0);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  T p100 = make_person(100);
  T p101 = make_person(101);
  T p102 = make_person(102);
  T p103 = make_person(103);

  assert(al_push_T(&arr, p100));
  assert(al_push_T(&arr, p101));
  assert(al_push_T(&arr, p102));
  assert(al_push_T(&arr, p103));

  assert(person_eq(arr[0], p100));
  assert(person_eq(arr[1], p101));
  assert(person_eq(arr[2], p102));
  assert(person_eq(arr[3], p103));

  assert(al_length(arr) == 4);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  T *arr1 = al_copy_T(arr);

  assert(al_length(arr) == 4);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  T *empty = al_empty_T(), *emptycopy = al_copy_T(empty);
  assert(al_length(emptycopy) == 0);
  assert(al_capacity(emptycopy) == ARRAYLIST_INIT_CAPACITY);

  assert(person_eq(arr1[0], p100));
  assert(person_eq(arr1[1], p101));
  assert(person_eq(arr1[2], p102));
  assert(person_eq(arr1[3], p103));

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

  T p100 = make_person(100);
  T p101 = make_person(101);
  T p102 = make_person(102);
  T p103 = make_person(103);

  assert(al_push_T(&arr, p100));
  assert(al_push_T(&arr, p101));
  assert(al_push_T(&arr, p102));
  assert(al_push_T(&arr, p103));

  assert(person_eq(arr[0], p100));
  assert(person_eq(arr[1], p101));
  assert(person_eq(arr[2], p102));
  assert(person_eq(arr[3], p103));

  assert(al_length(arr) == 4);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_swap_T(arr, 3, 0));

  assert(person_eq(arr[0], p103));
  assert(person_eq(arr[1], p101));
  assert(person_eq(arr[2], p102));
  assert(person_eq(arr[3], p100));
  assert(al_length(arr) == 4);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_swap_T(arr, 0, 3));
  assert(person_eq(arr[0], p100));
  assert(person_eq(arr[1], p101));
  assert(person_eq(arr[2], p102));
  assert(person_eq(arr[3], p103));
  assert(al_length(arr) == 4);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_swap_T(arr, 1, 2));
  assert(person_eq(arr[0], p100));
  assert(person_eq(arr[1], p102));
  assert(person_eq(arr[2], p101));
  assert(person_eq(arr[3], p103));
  assert(al_length(arr) == 4);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_swap_T(arr, 2, 0));
  assert(person_eq(arr[0], p101));
  assert(person_eq(arr[1], p102));
  assert(person_eq(arr[2], p100));
  assert(person_eq(arr[3], p103));
  assert(al_length(arr) == 4);
  assert(al_capacity(arr) == ARRAYLIST_INIT_CAPACITY);

  assert(al_swap_T(arr, al_length(arr), 103) == ARRAYLIST_FAIL);
  assert(al_swap_T(arr, 0, al_length(arr)) == ARRAYLIST_FAIL);

  assert(al_free(arr));
  PASS();
}

int main() {
  puts("=== Running ArrayList Tests for Person type ===\n");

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

  puts("\n=== All Tests Completed for Person type ===");

  return 0;
}
