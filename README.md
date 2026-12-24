<br/>

<div align="center">
  <img src="./assets/IMG_0129.PNG" width="520" alt="FCL">
</div>

<br>

# FCL: my own C utils library

Yet another C "standard library", developed for learning purposes as well as personal use.
It is composed of single header `STB style` modules, each file is self sufficient as they need no external dependencies other than libc.

## Contents

### arraylist.h

Generic, type safe and non-owning dynamic arrays.

#### Quickstart

- `al_define()` -> Define arraylist for the specified type. Generator macro.
- `al_create_*()` -> Creates a dynamic array of the specified size. Arraylist constructor.
- `al_push_*()` -> Appends an item to the tail an array.
- `al_rmat_*()` -> Removes item at the specified index.
- `al_free()` -> Frees an arraylist and it's contents. Arraylist destructor.

All normal array operations are allowed as `arraylists` are indistinguishable from native arrays.

#### Usage Example

```c

#define FCL_ARRAYLIST_IMPL
#include "arraylist.h"
#include <stdio.h>

ARRAYLIST_DEFINE(int, int);

int to_str_callback(char *buff, size_t size, int item) {
  return snprintf(buff, size, "%d", item);
}

int main() {
  int *array = al_empty_int();

  for (int i = -3; i < 5; i++)
    al_push_int(&array, i);

  puts("-> int arraylist:");
  al_print_int(array, to_str_callback);

  al_free(array);
  return 0;
}
```

---

### arena.h

Bump allocator, allows both static and dynamic allocations.

#### Quickstart

- `Arena` -> The `Arena` object. Created by `ARENA_INIT()`, `ARENA_GLOB_INIT()` and `ar_new`.
- `ARENA_INIT()` -> Initialize a fixed size `Arena` on the stack. `Arena` static constructor.
- `ARENA_GLOB_INIT()` -> Initialize a fixed size `Arena` globally. `Arena` static constructor.
- `ar_talloc()` -> Allocate an object of the specified type on an `Arena` with proper alignment. Allocator function.
- `ar_new()` -> Initialize a dynamic `Arena` on the heap. `Arena` dynamic constructor.
- `ar_destroy()` -> Destroys a dynamically allocated `Arena` structure from memory. `Arena` destructor.
- `ar_clear()` -> Frees an `Arena`'s memory pool.

#### Usage Example

```c
#include <string.h>
#define FCL_ARENA_IMPL
#include "arena.h"

struct house_t {
  const char* owner;
  char id[8];
  float volume, area;
};

int main() {
  Arena arena;
  ARENA_INIT(arena, KiB(1));

  for (int i = 1; i < 10; i++) {
    struct house_t* house =
      ar_talloc(&arena, struct house_t);
    house->owner = "Jimmy";
    char id[8] = {'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h'};
    memcpy(house->id, id, 8);
    house->volume = 10000;
    house->area = 1000;
  }

  ar_print(arena);

  return 0;
}
```
