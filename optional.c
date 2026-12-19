#define FCL_ARENA_IMPL
#include "arena.h"
#include "optional.h"
#include <string.h>
#include <stdio.h>

typedef struct house_t {
  const char* owner;
  char id[8];
  float volume, area;
} House;

OPTIONAL_DEFINE(House);

ar_init_glob(arena, KiB(1));

int main() {
  House *h = ar_talloc(&arena, House);
  char id[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
  *h = (House){ .owner = "Jimmy", .volume = 10, .area = 1 };
  memcpy(h->id, id, 8);

  opt_House opt = opt_of(h);
  if (opt.is_null) {
    puts("Optional is empty");
    return 1;
  }

  printf(
      "This optional holds: %s, %.2f, %.2f\n",
      opt.get->owner,
      opt.get->volume,
      opt.get->area
  );

  return 0;
}
