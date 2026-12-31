# FCL Coding Conventions

Coding conventions instructions for working in this repository (`fcl`): a collection
of single-header, embeddable C utility modules.

## Module structure

- **Single-header libraries**: every module is a header-only file with
  `static` / `static inline` function definitions. No companion `.c` files.
- **Include guard**: `FCL_<MODULE>_H` (e.g. `FCL_ARENA_H`, `FCL_ARRAYVIEW_H`,
  `FCL_LINKED_LIST_H`). Struct tags use the `fcl_` prefix (`fcl_arena`,
  `fcl_alctr`, `fcl_node`, `fcl_av_head`).
- **Implementation guard**: modules intended to be composed via `#define`
  blocks wrap their internals in `FCL_<MODULE>_IMPL` (e.g.
  `FCL_ARENA_IMPL`, `FCL_ARRAYVIEW_IMPL`).
- **File header block**: every module opens with a `/* ... */` comment
  describing:
  1. What the module is.
  2. The implementation strategy.
  3. Ownership semantics where applicable.
  4. An **"On error codes"** section listing the module's failure indicators
     (see below).

## Naming conventions

Use a short module prefix (lowercase) for everything in the module:
`ar` (arena), `av` (arrayview), `lv` (listview), `opt` (optional), `str`
(stringtype).

| Category | Pattern | Examples |
|---|---|---|
| Public functions / macros | `<mod>_<verb>` | `lv_append`, `av_push_name`, `ar_malloc` |
| Hidden helpers exposed for internals | `<mod>H_<name>` | `lvH_step_to`, `arH_align_up`, `avH_maxcap`, `strH_mallocator_alloc` |
| Private internals | `__<mod>I_<name>` (double underscore) | `__lvI_size_ptr`, `__avI_skiphead`, `__avI_gethead` |
| Constants / error macros | `<MODULE>_<NAME>` uppercase | `LV_OK`, `ARRAYVIEW_FAIL`, `ARENA_MAXSIZE` |
| Struct tags | `fcl_<name>` | `fcl_node`, `fcl_arena`, `fcl_av_head` |
| Typedef names (temporary) | short, capitalized or lowercase | `Node`, `Arena`, `Allocator`, `av_head` |
| Iteration macros | `<mod>_foreach` / `<mod>_iforeach` | `lv_foreach`, `av_iforeach` |
| Type-generic constructors | `<mod>_<verb>_<name>(T)` via macro | `ARRAYVIEW_DEFINE(name, T)` expands `av_new_name`, `av_push_name`, ... |

- **Generic type `T`**: modules either `typedef int T;` as a placeholder
  (*when not yet implemented*) or accept `T` through
  `#define`-based type-generic macros (arrayview, optional).
- Zero/default values of `T` use `<MOD>_DEFAULT_CONTENT ((T){0})` or
  `<MOD>_TYPEFAIL(T) ((T){0})`.

## Error codes and failure indicators

- Functions with no useful return value return an int code:
  `<MOD>_OK (1)` / `<MOD>_FAIL (0)`.
- Functions returning `size_t` signal failure with
  `<MOD>_SIZEFAIL` (= `SIZE_MAX`). **Always** use this for length/size
  accessors.
- Functions returning `T` signal failure with a zero-initiated value.
- Guard clauses use the shared macros defined per module:
  - `fcl_nullguard(pointer, message, errcode)` — log and early-return.
  - `fcl_log(message)` — prints `line N, func: message` to `stderr`.
  - ...
  These names are common across modules; do not rename them per module.

## Allocator interface

- Defined once behind `#ifndef FCL_ALLOCATOR` so modules can share it; the
  struct is `fcl_alctr` / `Allocator` with fields `contex`, `alloc`, `free`,
  `clear`.
- Every module that allocates accepts `const Allocator* alctr` as its first
  parameter and falls back to a default (`<mod>H_default_allocator`,
  typically `malloc`/`free`) via a resolver macro
  (e.g. `__alctr_or_default` / `__lvI`-style helpers).
- Arena-backed allocators are built with `ar_allocator(Arena*)` returning a
  value-initialized `Allocator`.

## Documentation style

Every public function gets a `/* ... */` block above it, in this style:

1. One-line summary of what it does and any notable behaviour (linking,
   index semantics, sentinel nodes, traversal optimization).
2. Parameter notes where non-obvious (callbacks like
   `int to_string(char* buf, size_t size, const T item)`, `NULL` fallbacks,
   capacity/growth semantics).
3. The allocator default note: *"Heap allocation with `malloc` is the default
   choice if `alctr` is `NULL`."*
4. A closing **"Returns ..."** line, e.g.:
   - `Returns NULL on failure.`
   - `Returns generic error codes <MOD>_OK / <MOD>_FAIL.`
   - `Returns <MOD>_SIZEFAIL in case of failure.`
   - `Returns <MOD>_DEFAULT_CONTENT if index is out of bounds or any error was
     encountered.`
   - ...
5. Caveats as `NOTE:` lines (non-ownership, UB with foreign pointers,
   truncation limits like `<MOD>_PRINTBUF`).
6. Unused self parameters get the `/* [[ unused ]] */ (void)self;` idiom.
