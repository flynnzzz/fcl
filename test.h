#ifndef FCL_TEST_H
#define FCL_TEST_H

#include <assert.h>

#define START_TEST(name)                                                       \
  printf("Running %s... ", name);                                              \
  fflush(stdout);
#define PASS() puts(" > PASSED")

#define testcase(case, ...)                                                    \
  static void test_##case (){                                                  \
      START_TEST("test_" #case);                                               \
      __VA_ARGS__                                                              \
      PASS();                                                                  \
}

#define tst_execute(name, ...)\
int main() {\
  puts("=== Running " name " Tests ===\n"); \
  __VA_ARGS__ \
  puts("\n=== All Tests Completed ==="); \
  return 0;\
}

#endif // FCL_TEST_H
