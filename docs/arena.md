# Arena Allocator (`arena.h`)

Arena allocator interface. Implementation is enabled by defining `FCL_ARENA_IMPL` before including the header.

## Constants


| Macro | Description |
|---|---|
| `ARENA_FAIL` | Failure return code (`0`). |
| `ARENA_OK` | Success return code (`1`). |
| `ARENA_MAXSIZE` | Maximum arena size (`SIZE_MAX`). |
| `ARENA_GROWTH_FACTOR` | Capacity multiplier used when a dynamic arena grows (`2`). |


### Size helpers


| Macro | Description |
|---|---|
| `KiB(n)` | `n` kilobytes in bytes. |
| `MiB(n)` | `n` megabytes in bytes. |
| `GiB(n)` | `n` gigabytes in bytes. |


### Alignment helpers

- `arH_align_up(current, alignment)` — align `current` up to a power-of-two `alignment`. Returns `NULL` on failure (alignment is zero or not a power of two).
- `arH_def_align(size)` — compute the default alignment for a generic memory block of `size`.

## Initialization

- `ARENA_GLOB_INIT(arena, cap)` — initialize a global-scope `Arena` variable with a static pool of `cap` bytes. `arena` must not already be declared.
- `ARENA_INIT(arena, cap)` — initialize a local-scope `Arena` variable with a stack pool of `cap` bytes. `arena` must already be declared.
  - **Warning:** large stack allocations can cause stack overflow.
- `ar_new(capacity)` — initialize an arena dynamically on the heap. Returns `NULL` on failure.

## Destruction

- `ar_destroy(arena)` — destroy an `Arena` instance. Only dynamic arenas can be destroyed; attempting to destroy a static arena fails. Returns `ARENA_OK` on success, `ARENA_FAIL` on failure.

## Allocation

- `ar_aligned_alloc(arena, n, alignment)` — allocate `n` bytes from `arena` with the provided `alignment`. Returns `NULL` on failure. Dynamic arenas grow automatically (`ARENA_GROWTH_FACTOR`) when there is not enough space; static arenas fail when capacity is reached.
- `ar_malloc(arena, n)` — allocate `n` bytes with alignment calculated from the requested size. Returns `NULL` on failure.
- `ar_talloc(arena, T)` — allocate an object of type `T`. Returns `NULL` on failure.
- `ar_ntalloc(arena, n, T)` — allocate an array of `n` elements of type `T`. Returns `NULL` on failure.

## Rewinding and clearing

- `ar_rewind(arena, n)` — clear `n` bytes from the end of the arena (clamped to the current offset). **Warning:** does not take alignment into account. Returns `ARENA_OK` on success, `ARENA_FAIL` on failure.
- `ar_clear(arena)` — clear all used bytes in the arena and reset the offset. Returns `ARENA_OK` on success, `ARENA_FAIL` on failure.

## Visualization

- `ar_print(arena)` — print a graphical representation of the arena to the console, including capacity, used space, remaining capacity, and a usage grid.

## Allocator interface

`Allocator` (guarded by `FCL_ALLOCATOR`) is a generic allocator interface with the following fields:

- `contex` — could be a block of memory or a struct pointer; its utilization is up to the user.
- `alloc` — allocator function.
- `free` — freeing function.
- `clear` — function that clears `contex`.

### Arena allocator functions

- `ar_allocator(arena)` — return an `Allocator` backed by the provided `Arena` as context.
  - `alloc` delegates to `ar_malloc`.
  - `free` is a no-op that logs and returns `ARENA_FAIL`.
  - `clear` delegates to `ar_clear`.
