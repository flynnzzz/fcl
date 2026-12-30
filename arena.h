/*
 * arena.h
 *
 * Bump allocator with static and dynamic pools, supporting custom allocation.
 *
 * This implementation uses a single contiguous memory block for allocations,
 * growing dynamically when needed if the arena is marked as `dynamic = true`.
 * Allocations are always bump-style without per-allocation deallocation.
 *
 * Ownership: The Arena struct owns its `_pool` buffer (either static or heap-allocated).
 * Users should call `ar_destroy()` for dynamic arenas to free memory; static arenas
 * use global/static memory that persists for the program's lifetime.
 *
 * **On error codes**:
 *
 * - Integer-returning functions: Return `ARENA_FAIL (0)` on error, `ARENA_OK (1)` on success.
 * - Functions returning pointers: Return `NULL` on allocation failure or invalid state.
 * - Functions returning `size_t`: Return `SIZE_MAX` (`ARENA_MAXSIZE`) to indicate failure.
 */


#ifndef FCL_ARENA_H
#define FCL_ARENA_H

#include <stdalign.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef FCL_ARENA_IMPL

#define ARENA_FAIL 0
#define ARENA_OK 1
#define ARENA_MAXSIZE (~(uint32_t)0) // 4 GiB
#define ARENA_GROWTH_FACTOR 2

#define KiB(n) ((size_t)(n) << 10)
#define MiB(n) ((size_t)(n) << 20)
#define GiB(n) ((size_t)(n) << 30)
#define KB(n) ((size_t)(n) * 1000)
#define MB(n) ((size_t)(n) * 1000000)
#define GB(n) ((size_t)(n) * 1000000000)

typedef unsigned char byte;
typedef uintptr_t uptr;

typedef struct fcl_arena {
  byte *_pool;
  size_t offset, capacity;
  bool dynamic;
} Arena;

#define fcl_log(message)                                                       \
  (fprintf(stderr, "line %d, %s: %s\n", __LINE__, __func__, message))

#define fcl_nullguard(pointer, message, errcode)                               \
  do {                                                                         \
    if (pointer == NULL) {                                                     \
      fcl_log(message);                                                        \
      return errcode;                                                          \
    }                                                                          \
  } while (0)

/*
 * Align `current` up to a power of two defined by `alignment`.
 *
 * Returns `NULL` on invalid alignment or failure.
 */
static inline uptr arH_align_up(uptr current, uptr alignment) {
  if (alignment == 0 || (alignment - 1) & alignment) {
    fcl_log("alignment must be a power of two different than zero");
    return (uptr)NULL;
  }
  return (current + (alignment - 1)) & ~(alignment - 1);
}

/*
 * Calculates the default alignment for a generic 
 * memory block of `size`.
 */
static inline size_t arH_def_align(size_t size) {
  if (size == 0) return 1;
  return size & (~size + 1);
}


/*
 * Initialize an `arena: Arena` variable in global scope
 *
 * `arena` must not be already declared.
 */
#define ARENA_GLOB_INIT(arena, cap)                                            \
  alignas(max_align_t) static byte __fcl_glob_pool_##arena[cap] = {};          \
  static Arena arena = {._pool = __fcl_glob_pool_##arena,                      \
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
#define ARENA_INIT(arena, cap)                                                 \
  alignas(max_align_t) byte __fcl_local_pool_##arena[cap] = {};                \
  arena = (Arena) {                                                            \
    ._pool = __fcl_local_pool_##arena, .capacity = cap, .offset = 0,           \
    .dynamic = false                                                           \
  }

/*
 * Initialize an arena dynamically in the heap.
 *
 * Returns `NULL` on failure.
 */
static Arena *ar_new(size_t capacity) {
  if (capacity >= ARENA_MAXSIZE) {
    fcl_log("cannot initialize over max capacity");
    return NULL;
  }

  Arena *arena = (Arena *)malloc(sizeof(Arena));
  if (!arena) {
    fcl_log("arena allocation failed");
    return NULL;
  }

  arena->_pool = (byte*)malloc(capacity);
  if (!arena->_pool) {
    fcl_log("memory allocation failed");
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
 * Returns `ARENA_OK (1)` on success, `ARENA_FAIL (0)` if arena is static or invalid.
 */
static inline int ar_destroy(Arena *arena) {
  fcl_nullguard(arena, "NULL pointer", ARENA_FAIL);
  fcl_nullguard(arena->_pool, "arena pool is a NULL pointer", ARENA_FAIL);

  if (arena->dynamic) {
    free(arena->_pool);
    free(arena);
    return ARENA_OK;
  }

  fcl_log("cannot destroy static arenas");
  return ARENA_FAIL;
}

/*
 * Allocate `n` bytes from `arena` with the provided `alignment`.
 *
 * Returns `NULL` on alignment error, invalid input, or if no space available
 * and arena is static. Dynamic arenas will grow when needed.
 */
static void *ar_aligned_alloc(Arena *arena, size_t n, size_t alignment) {
  fcl_nullguard(arena, "NULL pointer", NULL);

  if (alignment == 0 || (alignment - 1) & alignment) {
    fcl_log("alignment must be a power of two different than zero");
    return NULL;
  }

  uptr current = (uptr)(arena->_pool + arena->offset);
  uptr aligned = arH_align_up(current, alignment);
  size_t padding = (size_t)aligned - (size_t)current;

  if (padding + n >= ARENA_MAXSIZE) {
    fcl_log("requested allocation cannot be accepted");
    return NULL;
  }

  bool no_space = 
    arena->capacity - arena->offset < padding + n;

  if (no_space) {
    if (!arena->dynamic) {
      fcl_log("maximum capacity reached");
      return NULL;
    }

    size_t new_cap = arena->capacity;

#ifdef AR_DEBUG_LOG
      printf("requested: %zu\nmax: %ul\n", padding + n, ARENA_MAXSIZE);
#endif

    while (no_space) {
      if (new_cap >= ARENA_MAXSIZE) {
        fcl_log("maximum capacity reached");
        return NULL;
      }
      new_cap *= ARENA_GROWTH_FACTOR;
      no_space = new_cap - arena->offset < padding + n;

#ifdef AR_DEBUG_LOG
      printf("new cap: %zu\n", new_cap);
      printf("no space: %d\n", no_space);
#endif
    }

    byte* new_pool = (byte*)malloc(new_cap);
    memcpy(new_pool, arena->_pool, arena->capacity);
    free(arena->_pool);

    arena->_pool = new_pool;
    arena->capacity = new_cap;

    current = (uptr)(arena->_pool + arena->offset);
    aligned = arH_align_up(current, alignment);
  }

  arena->offset += padding + n;
  return (void *)aligned;
}

/*
 * Allocate `n` bytes with alignment calculated
 * based on the requested size.
 *
 * Returns `NULL` on failure.
 */
static inline void *ar_malloc(Arena* arena, size_t n) {
  return ar_aligned_alloc(arena, n, arH_def_align(n));
}

/*
 * Allocate an object of type `T`.
 *
 * Returns `NULL` on failure.
 */
#define ar_talloc(arena, T) (ar_aligned_alloc(arena, sizeof(T), alignof(T)))

/*
 * Allocate array of length `n` for the specified type.
 *
 * Returns `NULL` if requested size is too large or on allocation failure.
 */
#define ar_ntalloc(arena, n, T) \
  (((n) >= ARENA_MAXSIZE / sizeof(T)) ? NULL : ar_aligned_alloc(arena, (n) * sizeof(T), alignof(T)))

/*
 * Clear `n` bytes from `arena`.
 *
 * Warning: this function does not take into account alignment.
 *
 * Returns `ARENA_FAIL` on failure.
 */
static inline int ar_rewind(Arena *arena, size_t n) {
  fcl_nullguard(arena, "NULL pointer", ARENA_FAIL);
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
  fcl_nullguard(arena, "NULL pointer", ARENA_FAIL);
  memset(arena->_pool, 0, arena->offset);
  arena->offset = 0;
  return ARENA_OK;
}

/*
 * Print a graphical representation of `arena` to the console.
 */
static void ar_print(const Arena arena) {
  const size_t rows = 23, cols = 33;
  const double div = arena.capacity / (double)(rows * cols);
  const size_t scaled_offset = div == 0 ? 0 : arena.offset / div;

  printf("Capacity: %.3f KB\n", arena.capacity / (double)KB(1));
  printf("Used space: %.3f KB\n", arena.offset / (double)KB(1));
  printf("Remaining capacity: %.3f KB\n\n",
        (arena.capacity - arena.offset) / (double)KB(1));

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

#ifndef FCL_ALLOCATOR
#define FCL_ALLOCATOR

/*
 * Allocator interface.
 *
 * Fields:
 *
 * - `context`: 
 *    Context for allocator operations. Could be a block of memory,
 *    a pool allocator pointer, or any custom struct. How it's used
 *    is up to the user.
 *
 * - `alloc`: 
 *    Pointer to an allocation function that takes this Allocator
 *    instance and a size, returning a pointer to allocated memory
 *    on success or NULL on failure. 
 *
 * - `free`: 
 *    Optional freeing function. Some allocators such as arena allocators do not support
 *    per-allocation deallocation since they use bump allocation.
 *    The pointer may be a no-op implementation that returns failure.
 *
 * - `clear`: 
 *    Function to reset the allocator context to its initial state.
 *    Should restore all internal state and clear any allocated memory.
 */
typedef struct fcl_alctr {
  void* context;
/*
 * Allocator function.
 */
  void *(*alloc)(const struct fcl_alctr *self, size_t size);
/*
 * Freeing function.
 */
  int (*free)(const struct fcl_alctr* self, void *ptr);
/*
 * Clearing function.
 */
  int (*clear)(const struct fcl_alctr* self);
} Allocator;

#endif

static inline void* arH_allocator_alloc(const Allocator* self, size_t size) {
  fcl_nullguard(self, "NULL pointer", NULL);
  return ar_malloc((Arena*)self->context, size);
}

static int arH_allocator_free(const Allocator* self, void* ptr) {
  
  /* Arena allocators do not support per-allocation deallocation. 
   * This is a no-op implementation returning failure to indicate
   * that freeing individual allocations is not supported. */

  /* [[ unused ]] */
  (void)self;
  (void)ptr;

  fcl_log("no op");
  return ARENA_FAIL;
}

static inline int arH_allocator_clear(const Allocator* self) {
  fcl_nullguard(self, "NULL pointer", ARENA_FAIL);
  return ar_clear((Arena*)self->context);
}

/*
 * Returns an arena Allocator with the provided Arena as context.
 */
static inline Allocator ar_allocator(Arena* arena) {
  return (Allocator){
    .context = arena,
    .alloc = arH_allocator_alloc,
    .free = arH_allocator_free,
    .clear = arH_allocator_clear
  };
}

#endif  // FCL_ARENA_IMPL

#endif // FCL_ARENA_H
