#define FCL_ARENA_IMPL
#include <stdio.h>
#include <string.h>
#include "../optional.h"
#include "../arena.h"

typedef struct house_t {
  const char* owner;
  char id[9];
  float volume, area;
} House;

OPTIONAL_DEFINE(House);
ARENA_GLOB_INIT(arena, KiB(1));

static opt_House*
find_house_by_owner(House houses[], int len, const char* owner) {
  opt_House* opt = ar_talloc(&arena, opt_House);

  for (int i = 0; i < len; i++)
    if (strncmp(houses[i].owner, owner, 100) == 0) {
      *opt = opt_of_House(&houses[i]);
      return opt;
    }

  *opt = opt_empty_House();
  return opt;
}

int main() {
  House houses[] = {
    (House){ .owner = "Marlon", .id = "abcdefgh", .volume = 1000, .area = 100 },
    (House){ .owner = "Jimmy",  .id = "ijklmnop", .volume = 1200, .area = 120 },
    (House){ .owner = "Alice",  .id = "qrstuvwx", .volume = 850,  .area = 85 },
    (House){ .owner = "Bob",    .id = "yzabcdef", .volume = 1500, .area = 150 },
    (House){ .owner = "Carol",  .id = "ghijklmn", .volume = 950,  .area = 95 },
    (House){ .owner = "Dave",   .id = "opqrstuv", .volume = 1100, .area = 110 },
  };

  opt_House* jimmyshouse = 
    find_house_by_owner(houses, 6, "Jimmy");

  if (jimmyshouse->is_null) {
    puts("Optional is empty");
    return 1;
  }

  printf(
      "This optional holds: %s, %.2f, %.2f\n",
      jimmyshouse->get->owner,
      jimmyshouse->get->volume,
      jimmyshouse->get->area
      );

  return 0;
}
