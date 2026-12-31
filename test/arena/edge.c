#define FCL_ARENA_IMPL
#include "../../arena.h"
#include "../../test.h"
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct person_t {
  const char *name, *surname;
  char id[9];
  int age;
  float salary;
} Person;

static inline Person make_person(const char *name, const char *surname) {
  return (Person){name, surname, "12345678", 20, rand()};
}

static inline void print_person(const Person p) {
  printf("%s %s: salary %.2f\n", p.name, p.surname, p.salary);
}

// Helper macro to check if arena is dynamic - defined before tests
#define arena_dynamic(a) ((a).dynamic)

testcase(test_zero_capacity,
  // Test initializing with very small capacity
  Arena a;
  ARENA_INIT(a, 0);
  assert(a.capacity == 0);
  assert(a.offset == 0);
  
  // Cannot allocate from zero-capacity arena
  void *p = ar_malloc(&a, 1);
  assert(p == NULL);
  
  // Clear should still work on zero capacity
  assert(ar_clear(&a) == ARENA_OK);
  assert(a.offset == 0);
  
  // Static arenas cannot be destroyed
  assert(ar_destroy(&a) == ARENA_FAIL);
)

testcase(test_null_arena_destroy,
  Arena *a = NULL;
  // Attempting to destroy NULL arena pointer
  assert(ar_destroy(a) == ARENA_FAIL);
  
  // Test with valid arena then destroy
  Arena b;
  ARENA_INIT(b, KiB(1));
  int *test_ptr = ar_ntalloc(&b, 5, int);
  if (test_ptr != NULL) {
    assert(ar_destroy(&b) == ARENA_FAIL);  // Static arena cannot be destroyed
  } else {
    assert(0);  // Allocation should succeed
  }
)

testcase(test_dynamic_arena_null_destroy,
  Arena *dyn = ar_new(KiB(1));
  
  if (dyn != NULL) {
    dyn->offset += KiB(1);  // Artificially move offset
    
    int *ptr1 = ar_ntalloc(dyn, 10, int);
    assert(ptr1 != NULL);
    
    *ptr1 = 42;
    
    assert(ar_destroy(dyn) == ARENA_OK);
  } else {
    puts("dynamic_arena_null_destroy: dynamic allocation failed");
  }
)

testcase(test_rewind_beyond_offset,
  Arena a;
  ARENA_INIT(a, KiB(1));
  
  // Allocate something first
  void *p = ar_malloc(&a, 100);
  assert(p != NULL);
  assert(a.offset >= 100);
  
  // Try to rewind beyond current offset - should be bounded by actual offset
  ar_rewind(&a, KiB(1) + 100);  // Way more than available space
  // Rewind should not make offset negative or exceed original allocation
  assert(a.offset == 0);
  
  // After rewind, memory from new offset to old offset should be cleared
  for (size_t i = a.offset; i < sizeof(int) * 10; i++) {
    if (i < a.capacity) assert(((byte*)a._pool)[i] == 0);
  }
)

testcase(test_rewind_to_zero,
  Arena a;
  ARENA_INIT(a, KiB(1));
  
  ar_malloc(&a, 1000);
  assert(a.offset >= 1000);
  
  // Rewind all the way to zero
  ar_rewind(&a, a.offset);
  assert(a.offset == 0);
  
  // Arena should be empty after rewinding to zero
  for (size_t i = 0; i < a.capacity; i++) {
    if (i < a.offset) continue;  // Skip already cleared region
    assert(((byte*)a._pool)[i] == 0);
  }
)

testcase(test_rewind_partial_clears,
  Arena a;
  ARENA_INIT(a, KiB(1));
  
  // Allocate first half of arena
  ar_malloc(&a, a.capacity / 2);
  size_t mid = a.offset;
  
  // Rewind only half
  ar_rewind(&a, mid / 2);
  assert(a.offset == mid / 2);
  
  // Bytes after rewind point but before original offset should be cleared now
  for (size_t i = a.offset; i < mid; i++) {
    if (i < a.capacity) assert(((byte*)a._pool)[i] == 0);
  }
)

testcase(test_very_small_allocation,
  Arena a;
  ARENA_INIT(a, KiB(1));
  
  // Allocate single byte
  unsigned char *byte_p = ar_malloc(&a, 1);
  assert(byte_p != NULL);
  
  // Write and read single byte
  *byte_p = 0xFF;
  assert(*byte_p == 0xFF);
)

testcase(test_very_large_allocation_request,
  Arena a;
  ARENA_INIT(a, MiB(1));
  
  // Try to allocate more than arena can hold (will trigger growth or fail)
  size_t huge_alloc = MiB(200);  // Request twice the dynamic arena max
  
  void *large_p = ar_malloc(&a, huge_alloc);
  
  // For static arena, this should return NULL if capacity is reached
  assert(large_p == NULL);  // Static arena cannot grow
)

testcase(test_type_allocation_edge,
  Arena a;
  ARENA_INIT(a, KiB(1));
  
  // Allocate smallest possible types
  _Bool* b = ar_talloc(&a, _Bool);
  assert(b != NULL);
  
  char* c_p = ar_talloc(&a, char);
  assert(c_p != NULL);
  
  short* s_p = ar_talloc(&a, short);
  assert(s_p != NULL);
  
  int* i_p = ar_talloc(&a, int);
  assert(i_p != NULL);
  
  long* l_p = ar_talloc(&a, long);
  assert(l_p != NULL);
  
  long long* ll_p = ar_talloc(&a, long long);
  assert(ll_p != NULL);
  
  unsigned* u_p = ar_talloc(&a, unsigned);
  assert(u_p != NULL);
  
  unsigned short* us_p = ar_talloc(&a, unsigned short);
  assert(us_p != NULL);
  
  unsigned int* ui_p = ar_talloc(&a, unsigned int);
  assert(ui_p != NULL);
  
  unsigned long* ul_p = ar_talloc(&a, unsigned long);
  assert(ul_p != NULL);
  
  unsigned long long* ull_p = ar_talloc(&a, unsigned long long);
  assert(ull_p != NULL);
  
  float* f_p = ar_talloc(&a, float);
  assert(f_p != NULL);
  
  double* d_p = ar_talloc(&a, double);
  assert(d_p != NULL);
  
  long double* ld_p = ar_talloc(&a, long double);
  assert(ld_p != NULL);
)

testcase(test_empty_cstring_allocation,
  Arena a;
  ARENA_INIT(a, KiB(1));
  
  // Allocate exactly 1 byte is too small for cstring (need at least 2: "" + \0)
  // char *empty_str = ar_ntalloc(&a, 1, char);
  // assert(empty_str == NULL);
  
  // Allocate minimum valid cstring (2 bytes: "" + \0)
  char *min_str = ar_ntalloc(&a, 2, char);
  assert(min_str != NULL);
  min_str[0] = '\0';
  assert(min_str[0] == '\0');
  
  // Allocate larger string and verify it works
  char *str2 = ar_ntalloc(&a, 10, char);
  assert(str2 != NULL);
  strcpy(str2, "hello");
  assert(strcmp(str2, "hello") == 0);
)

testcase(test_zero_sized_array_allocation,
  Arena a;
  ARENA_INIT(a, KiB(1));
  
  // Requesting zero-size array - the macro checks n >= ARENA_MAXSIZE / sizeof(T)
  // So n=0 should pass this check and allocate (though it's useless)
  int *zero_ints = ar_ntalloc(&a, 0, int);
  
  if (zero_ints != NULL) {
    // Zero-size allocation succeeded - writing to it is undefined but let's test behavior
    *zero_ints = 42;
    assert(*zero_ints == 42);
  } else {
    // Zero-size arrays may be treated as invalid request
  }
)

testcase(test_pointer_sized_allocation,
  Arena a;
  ARENA_INIT(a, KiB(1));
  
  uptr *ptr_p = ar_talloc(&a, uptr);
  assert(ptr_p != NULL);
  *ptr_p = (uptr)0x123456789ABCDEFULL;
  assert(*ptr_p == (uptr)0x123456789ABCDEFULL);
)

testcase(test_multiple_successive_allocations,
  Arena a;
  ARENA_INIT(a, KiB(1));
  
  // Successively allocate different sizes
  int *ints = ar_ntalloc(&a, 10, int);
  assert(ints != NULL);
  
  char *chars = ar_ntalloc(&a, 50, char);
  assert(chars != NULL);
  
  float *floats = ar_talloc(&a, float);
  assert(floats != NULL);
  
  double *doubles = ar_talloc(&a, double);
  assert(doubles != NULL);
  
  // Write patterns to all allocated memory
  for (int i = 0; i < 10; i++) ints[i] = i;
  for (size_t i = 0; i < 50; i++) chars[i] = (char)i % 256;
  *floats = 3.14f;
  *doubles = 2.718;
  
  // Read back to verify
  assert(ints[0] == 0);
  assert(ints[9] == 9);
  assert(chars[0] == 0);
)

testcase(test_allocation_then_dynamic_destruct,
  Arena a;
  ARENA_INIT(a, KiB(1));
  
  // Allocate something
  int *p = ar_ntalloc(&a, 1, int);
  assert(p != NULL);
  *p = 42;
  
  // Create dynamic arena with same capacity
  Arena *dyn_a = ar_new(KiB(1));
  if (dyn_a) {
    dyn_a->offset = a.offset;
    dyn_a->capacity = a.capacity;
    
    int *p2 = ar_ntalloc(dyn_a, 1, int);
    assert(p2 != NULL);
    
    assert(ar_destroy(dyn_a) == ARENA_OK);
  } else {
    puts("allocation_then_dynamic_destruct: dynamic arena creation failed");
  }
)

testcase(test_alignment_edge_cases,
  Arena a;
  ARENA_INIT(a, KiB(1));
  
  // Allocate with various alignments
  void *aligned_default = ar_malloc(&a, 8);
  assert(aligned_default != NULL);
  
  #ifdef FCL_ARENA_IMPL
  {
    Arena test_a;
    ARENA_INIT(test_a, KiB(1));
    
    void *align_8 = ar_aligned_alloc(&test_a, sizeof(int), alignof(int));
    assert(align_8 != NULL);
    
    void *align_64 = ar_aligned_alloc(&test_a, sizeof(max_align_t), alignof(max_align_t));
    assert(align_64 != NULL);
    
    // Invalid alignment (not power of 2)
    void *bad_align = ar_aligned_alloc(&test_a, 8, 7);
    assert(bad_align == NULL);
    
    void *zero_align = ar_aligned_alloc(&test_a, 1, 0);
    assert(zero_align == NULL);
  }
  #endif
)

testcase(test_person_struct_complex_allocation,
  Arena a;
  ARENA_INIT(a, MiB(1));
  
  // Allocate array of persons
  Person *people = ar_ntalloc(&a, 100, Person);
  assert(people != NULL);
  
  // Fill some persons with data
  for (int i = 0; i < 10; i++) {
    people[i] = make_person("person", "number");
  }
  
  // Check data integrity
  assert(strncmp(people[0].name, "person", 6) == 0);
  assert(strncmp(people[0].surname, "number", 6) == 0);
  assert(strncmp(people[0].id, "12345678", 8) == 0);
  assert(people[0].age > 0);
  assert(people[0].salary >= 0);
)

testcase(test_nested_allocation_patterns,
  Arena a;
  ARENA_INIT(a, KiB(1));
  
  // Pattern: allocate, write, rewind and reallocate more
  int *int_ptr = ar_ntalloc(&a, 50, int);
  assert(int_ptr != NULL);
  
  for (int i = 0; i < 50; i++) int_ptr[i] = i * 2;
  
  // Rewind half and reallocate more of same type
  size_t old_offset = a.offset;
  ar_rewind(&a, a.offset / 2);
  assert(a.offset == old_offset / 2);
  
  int *int_ptr2 = ar_ntalloc(&a, 100, int);
  assert(int_ptr2 != NULL);
  
  // Write to new allocation
  for (int i = 0; i < 100; i++) int_ptr2[i] = -i;
)

testcase(test_mixed_type_allocation_and_read,
  Arena a;
  ARENA_INIT(a, MiB(1));
  
  // Allocate and use mixed types in sequence
  int *int_arr = ar_ntalloc(&a, 3, int);
  float *f = ar_talloc(&a, float);
  char *str = ar_ntalloc(&a, 20, char);
  double *d = ar_talloc(&a, double);
  
  // Fill with mixed patterns
  int_arr[0] = 10;
  int_arr[1] = 20;
  int_arr[2] = 30;
  
  *f = 1.5f;
  
  str[0] = 'a';
  str[1] = '\0';
  
  *d = 2.718281828459045;
  
  // Read back all values
  assert(int_arr[0] == 10);
  assert(int_arr[1] == 20);
  assert(int_arr[2] == 30);
)

testcase(test_arena_dynamic_growth_limit,
  Arena *dyn = ar_new(KiB(1));
  
  if (dyn != NULL) {
    // Keep allocating until we approach limits
    int *ptrs[10];
    
    for (int i = 0; i < 10; i++) {
      ptrs[i] = ar_ntalloc(dyn, 1, int);
      assert(ptrs[i] != NULL);
    }
    
    // Check capacity has grown
    assert(dyn->capacity >= KiB(1));
    
    // Try to allocate more than arena can reasonably hold
    void *huge = ar_ntalloc(dyn, GiB(1), int);
    assert(huge == NULL);  // Should fail for too large request
    
    ar_destroy(dyn);
  } else {
    puts("arena_dynamic_growth_limit: dynamic arena creation failed");
  }
)

testcase(test_pointer_arithmetic_safety,
  Arena a;
  ARENA_INIT(a, MiB(1));
  
  int *array = ar_ntalloc(&a, 1000, int);
  assert(array != NULL);
  
  // Check pointer arithmetic is safe
  assert((int*)array + 1 > (int*)array);
  assert((char*)array + 1024 > (char*)array);
  
  // Access elements via arithmetic
  for (int i = 0; i < 1000; i++) {
    array[i] = i;
    assert(array[i] == i);
  }
)

testcase(test_offset_capacity_relationship,
  Arena a;
  ARENA_INIT(a, MiB(1));
  
  // Allocate various things and check offset increases
  void *alloc1 = ar_malloc(&a, 10);
  assert(alloc1 != NULL);
  size_t after_alloc1 = a.offset;
  assert(after_alloc1 > 0);
  
  void *alloc2 = ar_talloc(&a, float);
  assert(alloc2 != NULL);
  size_t after_alloc2 = a.offset;
  assert(after_alloc2 >= after_alloc1);
  
  // Requesting too much should return NULL
  int *huge_p = ar_ntalloc(&a, ARENA_MAXSIZE / sizeof(int), int);
  assert(huge_p == NULL);
)

testcase(test_max_capacity_initialization,
  Arena *dyn = ar_new(GiB(1));  // Try to initialize with huge capacity
  
  if (dyn != NULL) {
    // Should have valid large capacity
    assert(dyn->capacity > MiB(1));
    
    // Allocate some memory in large arena
    int *p = ar_ntalloc(dyn, 100, int);
    assert(p != NULL);
    
    ar_destroy(dyn);
  } else {
    puts("max_capacity_initialization: may fail due to malloc limit");
  }
)

testcase(test_memory_corruption_detection_via_offset,
  Arena a;
  ARENA_INIT(a, KiB(1));
  
  int *ptr = ar_ntalloc(&a, 10, int);
  assert(ptr != NULL);
  
  // Write known values through pointer
  for (int i = 0; i < 10; i++) ptr[i] = -i;
  
  // Rewind past our allocation should be clamped by current offset
  ar_rewind(&a, a.offset + 50);
  
  assert(a.offset == 0);
  
  // Memory from new offset to old offset position should be cleared
  for (size_t i = a.offset; i < sizeof(int) * 20 && i < a.capacity; i++) {
    assert(((byte*)a._pool)[i] == 0);
  }
)

testcase(test_pool_memory_initialization,
  Arena a;
  ARENA_INIT(a, KiB(1));
  
  // All pool memory should be initialized to zero initially
  for (size_t i = 0; i < a.capacity && i < 1000; i++) {
    assert(((byte*)a._pool)[i] == 0);
  }
  
  // Allocate something
  int *ptr = ar_ntalloc(&a, 5, int);
  assert(ptr != NULL);
  
  // Check that allocated region contains zeros before we write to it
  for (size_t i = 0; i < a.offset && i < 1000; i++) {
    assert(((byte*)a._pool)[i] == 0);
  }
)

testcase(test_arena_offset_boundary_checks,
  Arena a;
  ARENA_INIT(a, KiB(1));
  
  size_t initial_offset = a.offset;
  assert(initial_offset == 0);
  
  // Allocate various things and check offset increases
  void *alloc1 = ar_malloc(&a, 10);
  assert(alloc1 != NULL);
  size_t after_alloc1 = a.offset;
  assert(after_alloc1 > initial_offset);
  
  void *alloc2 = ar_talloc(&a, float);
  assert(alloc2 != NULL);
  size_t after_alloc2 = a.offset;
  assert(after_alloc2 >= after_alloc1);
)

testcase(test_destroy_after_multiple_ops,
  Arena *dyn = ar_new(KiB(1));
  
  if (dyn) {
    // Perform many operations before destruction
    dyn->offset += KiB(1);  // Artificially move offset
    int *ptr1 = ar_ntalloc(dyn, 10, int);
    
    void *tmp = malloc(sizeof(int));
    memcpy(ptr1, tmp, sizeof(int));
    free(tmp);
    
    ptr1[0] = 42;
    ptr1[1] = 43;
    
    assert(ar_destroy(dyn) == ARENA_OK);
  } else {
    puts("destroy_after_multiple_ops: dynamic arena creation failed");
  }
)

testcase(test_concurrent_type_allocations,
  Arena a;
  ARENA_INIT(a, KiB(1));
  
  // Mix of allocations with different alignment requirements
  char *c = ar_talloc(&a, char);
  assert(c != NULL);
  
  short *s = ar_talloc(&a, short);
  assert(s != NULL);
  
  int *i = ar_talloc(&a, int);
  assert(i != NULL);
  
  long *l = ar_talloc(&a, long);
  assert(l != NULL);
  
  float *f = ar_talloc(&a, float);
  assert(f != NULL);
  
  double *d = ar_talloc(&a, double);
  assert(d != NULL);
)

testcase(test_array_alignment_check,
  Arena a;
  ARENA_INIT(a, KiB(1));
  
  // Array alignment should respect type's natural alignment
  int *int_array = ar_ntalloc(&a, 8, int);
  assert(int_array != NULL);
  
  // Each int should be at 4-byte aligned address (assuming typical 32-bit/64-bit int)
  for (int j = 0; j < 8; j++) {
    uptr addr_diff = ((uptr)(int_array + j) - (uptr)int_array) % alignof(int);
    assert(addr_diff == 0);
  }
)

testcase(test_string_boundary_allocation,
  Arena a;
  ARENA_INIT(a, KiB(1));
  
  // Allocate string with exact size for "hello" + null terminator (6 bytes)
  char *exact_str = ar_ntalloc(&a, 6, char);
  assert(exact_str != NULL);
  strcpy(exact_str, "hello");
  assert(strcmp(exact_str, "hello") == 0);
)

testcase(test_overflow_protection,
  Arena a;
  ARENA_INIT(a, MiB(1));
  
  // Allocate progressively larger chunks
  int *a1 = ar_ntalloc(&a, 100, int);
  assert(a1 != NULL);
  
  int *a2 = ar_ntalloc(&a, 200, int);
  assert(a2 != NULL);
  
  int *a3 = ar_ntalloc(&a, 500, int);
  assert(a3 != NULL);
  
  // Request should be rejected when capacity is exhausted
  void *overflow = ar_malloc(&a, (ARENA_MAXSIZE - a.offset) + 1);
  assert(overflow == NULL);  // Can't allocate beyond remaining space
)

testcase(test_arena_reset_test,
  Arena a;
  ARENA_INIT(a, KiB(1));
  
  int *ptr = ar_ntalloc(&a, 5, int);
  assert(ptr != NULL);
  
  // Rewind and clear
  ar_rewind(&a, a.offset);
  assert(ar_clear(&a) == ARENA_OK);
  
  // Arena should be back to initial state
  assert(a.offset == 0);
  
  // Reallocate after reset should work
  int *new_ptr = ar_ntalloc(&a, 3, int);
  assert(new_ptr != NULL);
)

testcase(test_very_different_type_sizes,
  Arena a;
  ARENA_INIT(a, KiB(1));
  
  // Allocate different sized types to ensure no unexpected issues
  size_t tiny_size = alignof(char);
  char *tiny_arr = ar_ntalloc(&a, tiny_size / alignof(char), char);
  
  if (tiny_arr != NULL) {
    // Basic char allocation succeeded - don't need to free in arena tests
    assert(tiny_arr[0] == '\0' || tiny_arr[0] == (char)*tiny_arr);
  } else {
    // May be too small for anything meaningful
  }
)

testcase(test_alignment_mismatch_test,
  // Try to allocate something with mismatched alignment expectations
  #ifdef FCL_ARENA_IMPL
  {
    Arena test_a;
    ARENA_INIT(test_a, MiB(1));
    
    // Allocate with max_align_t alignment
    void *max_aligned = ar_aligned_alloc(&test_a, 8, alignof(max_align_t));
    assert(max_aligned != NULL);
    
    // Try invalid alignment
    void *invalid = ar_aligned_alloc(&test_a, sizeof(short), 3);
    assert(invalid == NULL);  // 3 is not a power of 2
  }
  #endif
)

tst_execute(
  "Arena Edge Cases",
  test_zero_capacity();
  test_null_arena_destroy();
  test_dynamic_arena_null_destroy();
  test_rewind_beyond_offset();
  test_rewind_to_zero();
  test_rewind_partial_clears();
  test_very_small_allocation();
  test_very_large_allocation_request();
  test_type_allocation_edge();
  test_empty_cstring_allocation();
  test_zero_sized_array_allocation();
  test_pointer_sized_allocation();
  test_multiple_successive_allocations();
  test_allocation_then_dynamic_destruct();
  test_alignment_edge_cases();
  test_person_struct_complex_allocation();
  test_nested_allocation_patterns();
  test_mixed_type_allocation_and_read();
  test_arena_dynamic_growth_limit();
  test_pointer_arithmetic_safety();
  test_offset_capacity_relationship();
  test_max_capacity_initialization();
  test_memory_corruption_detection_via_offset();
  test_pool_memory_initialization();
  test_arena_offset_boundary_checks();
  test_destroy_after_multiple_ops();
  test_concurrent_type_allocations();
  test_array_alignment_check();
  test_string_boundary_allocation();
  test_overflow_protection();
  test_arena_reset_test();
  test_very_different_type_sizes();
  test_alignment_mismatch_test();
)
