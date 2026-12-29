# FCL Development Guide

## Build & Test Commands

**Build all modules and tests:**
```bash
make        # compiles all app targets and test binaries
```

**Run full test suite:**
```bash
make test   # runs valgrind on all test binaries
```

**Clean build artifacts:**
```bash
make clean  # removes everything in bin/
```

**Run a single module's showcase:**
```bash
make arrayview   # compiles and runs ./bin/arrayview
# similarly: arena, optional, listview
```

## Repository Structure

- **`*.h` at root**: Single-header STB-style modules (e.g. `arrayview.h`, `arena.h`)
- **`showcase/`**: Example programs demonstrating each module's API
- **`test/<module>/`**: Test cases for each module, organized in subfolders
  - `test/*.c` — unit tests using the `testcase()` macro from `test.h`
- **`bin/`**: Compiled binaries (apps and tests)
- **`log/`**: Valgrind output logs

## Module Boundaries

Each header is self-sufficient with no external dependencies beyond libc. The modules are:

| Header | Description |
|--------|-------------|
| `arrayview.h` | Generic, type-safe non-owning dynamic arrays |
| `arena.h` | Bump allocator (static/dynamic pool) |
| `listview.h` | Circular, non-owning doubly-linked lists |
| `optional.h` | Optional-type wrapper via macro |

## Key Development Patterns

### Including a module

Define the implementation macro **before** including:

```c
#define FCL_ARENA_IMPL
#include "arena.h"

#define FCL_ARRAYVIEW_IMPL
#include "arrayview.h"

#define FCL_LISTVIEW_IMPL
#include "listview.h"
```

### Using `ARRAYVIEW_DEFINE` or `LISTVIEW_DEFINE`

These macros generate type-specific functions:

```c
ARRAYVIEW_DEFINE(Name, T);      // for arrayview
LISTVIEW_DEFINE(Name, T);      // for listview
OPTIONAL_DEFINE(int);          // for optional
```

The macro argument `T` can be any type (e.g. `int`, `void*`, etc...).

### Error handling

- Functions without useful returns: return `MODULE_OK (1)` / `MODULE_FAIL (0)`
- Functions returning `size_t`: return `MODULE_SIZEFAIL` (= `SIZE_MAX`) on error
- Functions returning `T`: return zero-initialized value on failure

Guard clauses use module-specific macros like `fcl_nullguard()`, `fcl_log()`.

## Testing Guidelines

Tests live in `test/<module>/` and use the `testcase()` macro from `test.h`:

```c
#define testcase(name, ...)
  static void test_##name(){
      START_TEST("test_" #name);
      __VA_ARGS__
      PASS();
  }
```

Always run valgrind on tests to check for memory issues:

```bash
make av-test ar-test lv-test   # runs all valgrind-based tests
```

## Module Composition Rules

Since modules are header-only with static implementations:

- Never include a module in more than one translation unit without `FCL_<MODULE>_IMPL` defined
- For showcase/demo programs, place code in `showcase/<name>.c` with appropriate include guards
