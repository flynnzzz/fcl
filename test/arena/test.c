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

// size = 40

static inline Person make_person(const char *name, const char *surname) {
  return (Person){name, surname, "12345678", 20, rand()};
}

static inline void print_person(const Person p) {
  printf("%s %s: salary %.2f\n", p.name, p.surname, p.salary);
}

ARENA_GLOB_INIT(Glob, KiB(1));

testcase(test_arena_global_init,
  assert(Glob.capacity == KiB(1));
  assert(Glob.offset == 0);
)

testcase(test_arena_global_alloc,
  int *d = ar_ntalloc(&Glob, 1, int);
  assert(Glob.offset == 4);
  int *e = ar_ntalloc(&Glob, 1, int);
  assert(Glob.offset == 8);
  int *f = ar_ntalloc(&Glob, 1, int);
  assert(Glob.offset == 12);

  *d = 40;
  *e = 50;
  *f = 60;

#ifdef AR_DEBUG_LOG
  printf("global alloc: %d, %d, %d\n", *d, *e, *f);
#endif
)

testcase(test_arena_stack_init,
  Arena stck;
  ARENA_INIT(stck, KiB(2));
  assert(stck.capacity == KiB(2));
  assert(stck.offset == 0);
)

testcase(test_arena_stack_alloc,
  Arena stck;
  ARENA_INIT(stck, KiB(2));

  int *d = ar_ntalloc(&stck, 1, int);
  assert(stck.offset == 4);
  int *e = ar_ntalloc(&stck, 1, int);
  assert(stck.offset == 8);
  int *f = ar_ntalloc(&stck, 1, int);
  assert(stck.offset == 12);

  *d = 40;
  *e = 50;
  *f = 60;

#ifdef AR_DEBUG_LOG
  printf("stack alloc: %d, %d, %d\n", *d, *e, *f);
#endif
)

testcase(test_arena_dyn_init,
  Arena *dyn = ar_new(MiB(1));
  assert(dyn->capacity == MiB(1));
  assert(dyn->offset == 0);

  ar_destroy(dyn);
)

testcase(test_arena_dyn_alloc,
  Arena *dyn = ar_new(KiB(1));
  assert(dyn->offset == 0);

  int *a = ar_ntalloc(dyn, 1, int);
  assert(dyn->offset == 4);
  int *b = ar_ntalloc(dyn, 1, int);
  assert(dyn->offset == 8);
  int *c = ar_ntalloc(dyn, 1, int);
  assert(dyn->offset == 12);

  *a = 10;
  *b = 20;
  *c = 30;

#ifdef AR_DEBUG_LOG
  printf("dyb alloc: %d, %d, %d\n", *a, *b, *c);
#endif

  ar_destroy(dyn);
)

testcase(test_struct_alloc,
  Arena stack;
  ARENA_INIT(stack, MiB(1));

  int *i1 = ar_ntalloc(&stack, 1, int);
  assert(stack.offset == sizeof(int));
#ifdef AR_DEBUG_LOG
  printf("\noffset: %zu\n", stack.offset);
#endif

  Person *p1 = ar_ntalloc(&stack, 1, Person);
  assert(stack.offset >= sizeof(int) + sizeof(Person));
#ifdef AR_DEBUG_LOG
  printf("offset: %zu\n", stack.offset);
#endif

  Person *p2 = ar_ntalloc(&stack, 1, Person);
  assert(stack.offset >= sizeof(int) + 2 * sizeof(Person));
#ifdef AR_DEBUG_LOG
  printf("offset: %zu\n", stack.offset);
#endif

  const char *string = ar_ntalloc(&stack, 201, char);
  assert(stack.offset >= sizeof(int) + 2 * sizeof(Person) + 201);
#ifdef AR_DEBUG_LOG
  printf("offset: %zu\n", stack.offset);
#endif

  Person *p3 = ar_ntalloc(&stack, 1, Person);
  assert(stack.offset >= sizeof(int) + 3 * sizeof(Person) + 200);
#ifdef AR_DEBUG_LOG
  printf("offset: %zu\n", stack.offset);
#endif

  *i1 = 100;

  *p1 = make_person("mario", "mario");
  *p2 = make_person("luigi", "mario");
  *p3 = make_person("bowser", "bowser");

  string = "";
  printf("%s", string);
#ifdef AR_DEBUG_LOG
  puts("");
  print_person(*p1);
  print_person(*p2);
  print_person(*p3);
#endif
)

testcase(test_various_allocs,
  Arena stack;
  ARENA_INIT(stack, KiB(1));

  int *i1 = ar_ntalloc(&stack, 1, int);
  *i1 = 100;
#ifdef AR_DEBUG_LOG
  puts("\n1) int allocated");
  ar_print(stack);
#endif

  Person *p1 = ar_ntalloc(&stack, 1, Person);
  *p1 = make_person("mario", "mario");
#ifdef AR_DEBUG_LOG
  puts("2) Person allocated");
  ar_print(stack);
#endif

  const char *string = ar_ntalloc(&stack, 201, char);
  string = "";
  printf("%s", string);
#ifdef AR_DEBUG_LOG
  puts("3) cstring allocated");
  ar_print(stack);
#endif

  float *f1 = ar_ntalloc(&stack, 1, float);
  *f1 = 9.0f;
#ifdef AR_DEBUG_LOG
  puts("\n4) float allocated");
  ar_print(stack);
#endif

  double *arr = ar_ntalloc(&stack, 80, double);

  if (!arr) {
    puts("allocation failed");
    return;
  }
  for (int i = 0; i < 80; i++)
    arr[i] = (double)i;

#ifdef AR_DEBUG_LOG
  puts("\n5) double array allocated");
  ar_print(stack);
#endif

  uptr *ptr = ar_ntalloc(&stack, 1, uptr);
  *ptr = 1000L;

#ifdef AR_DEBUG_LOG
  puts("\n6) uintptr_t allocated");
  ar_print(stack);
#endif
)

testcase(test_arena_destroy,
  Arena a;
  ARENA_INIT(a, KiB(1));
  ar_ntalloc(&a, 10, int);
  assert(ar_destroy(&a) == ARENA_FAIL);

  Arena * b = ar_new(KiB(1));
  assert(ar_destroy(b) == ARENA_OK);
  b = ar_new(KiB(1));
  ar_ntalloc(b, 10, double);
  ar_ntalloc(b, 7, long);
  ar_ntalloc(b, 11, unsigned);
  assert(ar_destroy(b) == ARENA_OK);
)

testcase(test_arena_rewind,
  Arena a;
  ARENA_INIT(a, KiB(1));
  ar_malloc(&a, 500);
  assert(a.offset == 500);
  ar_rewind(&a, 250);
  assert(a.offset == 250);
  ar_rewind(&a, 150);
  assert(a.offset == 100);
  for (int i = 150; i < 500; i++) {
    assert(a._pool[i] == 0);
  }
)

testcase(test_arena_clear,
  Arena a;
  ARENA_INIT(a, KiB(1));
  ar_ntalloc(&a, 100, int);

  ar_clear(&a);
  for (int i = 0; i < 1000; i++) {
    assert(a._pool[i] == 0);
  }
)

testcase(test_arena_print,
  Arena a, b, c, d;
  ARENA_INIT(a, 10);
  ar_malloc(&a, 10);
  ARENA_INIT(b, 100);
  ar_malloc(&b, 10);
  ARENA_INIT(c, 1000);
  ar_malloc(&c, 10);
  ARENA_INIT(d, 10000);
  ar_malloc(&d, 10);

#ifdef AR_DEBUG_LOG
  ar_print(a);
  ar_print(b);
  ar_print(c);
  ar_print(d);
#endif

)

testcase(test_arena_grow,
  Arena* a = ar_new(sizeof(int));
  assert(a->capacity == sizeof(int));
#ifdef AR_DEBUG_LOG
  printf("\ncapacity: %zu\n", a->capacity);
#endif

  ar_talloc(a, int);
  assert(a->capacity == sizeof(int));
#ifdef AR_DEBUG_LOG
  printf("capacity: %zu\n", a->capacity);
#endif

  ar_talloc(a, int);
  assert(a->capacity == ARENA_GROWTH_FACTOR * sizeof(int));
#ifdef AR_DEBUG_LOG
  printf("capacity: %zu\n", a->capacity);
#endif

  ar_ntalloc(a, 10, int);
#ifdef AR_DEBUG_LOG
  printf("capacity: %zu\n", a->capacity);
#endif

  ar_ntalloc(a, 10, Person);
#ifdef AR_DEBUG_LOG
  printf("capacity: %zu\n", a->capacity);
#endif

  ar_destroy(a);
)

tst_execute(
  "Arena",
  test_arena_global_init();
  test_arena_global_alloc();
  test_arena_stack_init();
  test_arena_stack_alloc();
  test_arena_dyn_init();
  test_arena_dyn_alloc();
  test_struct_alloc();
  test_various_allocs();
  test_arena_destroy();
  test_arena_rewind();
  test_arena_clear();
  test_arena_print();
  test_arena_grow();
)
