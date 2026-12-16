/*
 * arena.h
 *
 * Arena allocator interface.
 *
 */

#ifndef FCUL_ARENA_H
#define FCUL_ARENA_H

#include <stdalign.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ARENA_FAIL 0
#define ARENA_OK 1
#define ARENA_MAXSIZE SIZE_MAX

#define KiB(n) ((size_t)(n) << 10)
#define MiB(n) ((size_t)(n) << 20)
#define GiB(n) ((size_t)(n) << 30)

typedef unsigned char byte;
typedef uintptr_t uptr;

typedef struct fcul_arena {
  byte *_pool;
  size_t offset, capacity;
  bool dynamic;
} Arena;

#define arH_log(message)                                                       \
  (fprintf(stderr, "line %d, %s: %s\n", __LINE__, __func__, message))

#define arH_nullguard(pointer, message, errcode)                               \
  do {                                                                         \
    if (pointer == NULL) {                                                     \
      arH_log(message);                                                        \
      return errcode;                                                          \
    }                                                                          \
  } while (0)

/*
 * Align `current` up to a power of two defined by `alignment`.
 *
 * Returns `NULL` on failure.
 */
static inline uptr arH_align(uptr current, uptr alignment) {
  if (alignment == 0 || (alignment - 1) & alignment) {
    arH_log("alignment must be a power of two different than zero");
    return (uptr)NULL;
  }
  return (current + (alignment - 1)) & ~(alignment - 1);
}

/*
 * Initialize an `arena: Arena` variable in global scope
 *
 * `arena` must not be already declared.
 */
#define ar_init_glob(arena, cap)                                               \
  static byte __fcul_glob_pool_##arena[cap] = {0};                             \
  static Arena arena = {._pool = __fcul_glob_pool_##arena,                     \
                        .capacity = cap,                                       \
                        .offset = 0,                                           \
                        .dynamic = false}

/*
 * Initialize an `arena: Arena` variable in the local function scope.
 *
 * Warning: use this function with caution as large stack allocations can cause overflow.
 *
 * `arena` is expected to be already declared.
 */
#define ar_init(arena, cap)                                                    \
  byte __fcul_local_pool_##arena[cap] = {0};                                   \
  arena = (Arena) {                                                            \
    ._pool = __fcul_local_pool_##arena, .capacity = cap, .offset = 0,          \
    .dynamic = false                                                           \
  }

/*
 * Initialize an arena dynamically in the heap.
 *
 * Returns `NULL` on failure.
 */
static Arena *ar_dynit(size_t capacity) {
  Arena *arena = (Arena *)malloc(sizeof(Arena));
  if (!arena) {
    arH_log("arena allocation failed");
    return NULL;
  }

  arena->_pool = (byte *)calloc(capacity, 1);
  if (!arena->_pool) {
    arH_log("memory allocation failed");
    free(arena);
    return NULL;
  }

  arena->capacity = capacity;
  arena->offset = 0;
  arena->dynamic = true;
  return arena;
}

/*
 * `Arena` instance deconstructor.
 *
 * Returns `ARENA_FAIL` on failure.
 */
static inline int ar_destroy(Arena *arena) {
  arH_nullguard(arena, "NULL pointer", ARENA_FAIL);
  arH_nullguard(arena->_pool, "arena pool is a NULL pointer", ARENA_FAIL);

  if (arena->dynamic) {
    free(arena->_pool);
    free(arena);
    return ARENA_OK;
  }

  arH_log("cannot destroy static arenas");
  return ARENA_FAIL;
}

/*
 * Allocate `n` bytes from `arena` without alignment.
 *
 * Returns `NULL` on failure.
 */
static void *ar_alloc_raw(Arena *arena, size_t n) {
  arH_nullguard(arena, "NULL pointer", NULL);

  if (arena->capacity - arena->offset < n) {
    arH_log("maximum capacity reached");
    return NULL;
  }

  size_t current = (size_t)(arena->_pool + arena->offset);
  arena->offset += n;
  return (void *)current;
}

/*
 * Allocate `n` bytes from `arena` with the provided `alignment`.
 *
 * Returns `NULL` on failure.
 */
static void *ar_alloc_align(Arena *arena, size_t n, size_t alignment) {
  arH_nullguard(arena, "NULL pointer", NULL);

  if (alignment == 0 || (alignment - 1) & alignment) {
    arH_log("alignment must be a power of two different than zero");
    return NULL;
  }

  uptr current = (uptr)(arena->_pool + arena->offset);
  uptr aligned = arH_align(current, alignment);
  size_t padding = (size_t)aligned - (size_t)current;

  if (arena->capacity - arena->offset < padding + n) {
    arH_log("maximum capacity reached");
    return NULL;
  }

  arena->offset += padding + n;
  return (void *)aligned;
}

/*
 * Allocate `n` bytes from `arena` for type `T`.
 *
 * Returns `NULL` on failure.
 */
#define ar_alloc(arena, n, T) ((n >= ARENA_MAXSIZE / sizeof(T)) ? NULL : ar_alloc_align(arena, (n) * sizeof(T), alignof(T)))

/*
 * Clear `n` bytes from `arena`.
 *
 * Warning: this function does not take into account alignment.
 *
 * Returns `ARENA_FAIL` on failure.
 */
static inline int ar_rewind(Arena *arena, size_t n) {
  arH_nullguard(arena, "NULL pointer", ARENA_FAIL);

  n = arena->offset < n ? arena->offset : n;
  memset(arena->_pool + arena->offset - n, 0, n);
  arena->offset -= n;
  return ARENA_OK;
}

/*
 * Clear all bytes from `arena`.
 *
 * Returns `ARENA_FAIL` on failure.
 */
static inline int ar_clear(Arena *arena) {
  arH_nullguard(arena, "NULL pointer", ARENA_FAIL);
  memset(arena->_pool, 0, arena->offset);
  arena->offset = 0;
  return ARENA_OK;
}

/*
 * Print a graphical representation of `arena` to the console.
 */
static inline void ar_print(const Arena arena) {
  const size_t rows = 23, cols = 33;
  const double div = arena.capacity / (double)(rows * cols);
  const size_t scaled_offset = div == 0 ? 0 : arena.offset / div;

  printf("Used space: %.3f KB\n", arena.offset / (float)KiB(1));

  printf("Remaining capacity: %.3f KB\n\n",
        (arena.capacity - arena.offset) / (float)KiB(1));

  size_t k = 0;
  for (size_t i = 0; i < rows; i++) {
    for (size_t j = 0; j < cols; j++) {
      if (j == 0) {
        printf("  |");
      }
      printf(k < scaled_offset ? "o" : "-");
      if (j == cols - 1) {
        puts("|");
      }
      k++;
    }
  }
  puts("");
}

#ifndef FCUL_ALLOCATOR
#define FCUL_ALLOCATOR

/*
 * Allocator interface.
 *
 * Members:
 *
 * - `contex`: 
 *    Could be a block of memory or a struct pointer, 
 *    how it's utilized is completely up to the user.
 *
 * - `alloc`: 
 *    Basic allocator function.
 *
 * - `free`: 
 *    Basic free function.
 *
 * - `clear`: 
 *    Function that clears `contex`.
 */
typedef struct fcul_alctr {
  void* contex;
  void *(*alloc)(struct fcul_alctr *self, size_t size);
  int (*free)(struct fcul_alctr* self, void *ptr);
  int (*clear)(struct fcul_alctr* self);
} Allocator;

#endif

static inline void* arH_allocator_alloc(Allocator* self, size_t size) {
  arH_nullguard(self, "NULL pointer", NULL);
  return ar_alloc_raw(self->contex, size);
}

static int arH_allocator_free(Allocator* self, void* ptr) {
  arH_nullguard(self, "NULL pointer", ARENA_FAIL);
  arH_nullguard(ptr, "NULL pointer", ARENA_FAIL);

  /* [[ unused ]] */
  (void)self;
  (void)ptr;

  arH_log("no op");
  return ARENA_FAIL;
}

static inline int arH_allocator_clear(Allocator* self) {
  arH_nullguard(self, "NULL pointer", ARENA_FAIL);
  return ar_clear(self->contex);
}

/*
 * Returns an arena `Allocator` with the provided
 * `Arena` as context.
 */
Allocator ar_new_allocator(Arena* arena) {
  return (Allocator){
    .contex = arena,
    .alloc = arH_allocator_alloc,
    .free = arH_allocator_free,
    .clear = arH_allocator_clear
  };
}

#endif // FCUL_ARENA_H
