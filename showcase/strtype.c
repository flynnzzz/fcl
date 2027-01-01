#include "../strtype.h"
#define FCL_ARENA_IMPL
#include "../arena.h"
#include <stddef.h>

ARENA_GLOB_INIT(G_arena, KiB(1));

int main() {
  Allocator alctr = ar_allocator(&G_arena);

  String* str = str_new(&alctr, "Hello");
  str = str_ccat(&alctr, str, ", ");
  str = str_ccat(&alctr, str, "Elliott");
  str = str_ccat(&alctr, str, "!");

  str = str_ccat(&alctr, str,
    "\nA tiny robot found a door in the garden.\n"
    "It knocked once, and a sleepy beetle opened it.\n"
    "\"You’re just in time,\" said the beetle. \"The moon is rising!\"\n"
    "Together, they climbed the hill to watch the stars appear."
 );

  str = str_replace(&alctr, str, " ", "\t");

  str_println(str);

  return 0;
}
