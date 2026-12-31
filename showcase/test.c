#include "../test.h"
#include <assert.h>
#include <stdio.h>

testcase
(
  test_testing_test,
  puts("\ntesting the test case header");
)

testcase
(
  test_printf,
  assert(printf("\nint: %d\n", 0));
  assert(printf("float: %.2f\n", 3.14));
  assert(printf("char: %c\n", 't'));
  assert(printf("cstring: %s\n", "testing"));
)

testcase
(
  test_additon,
  assert(1 + 1 == 2);
  assert(2 + 2 == 4);
  assert(3 + 3 == 6);
  assert(4 + 4 == 8);
)

tst_execute(
  "Testing",
  test_testing_test();
  test_printf();
  test_additon();
)
