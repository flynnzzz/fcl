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

---

# File editing rules

## Every edit
1. Read the target lines right before editing. Never edit from memory.
2. Copy the old text exactly: same tabs, spaces and backslashes. Do not include line numbers from the viewer.
3. The old text must match exactly once. If it matches more than once, add surrounding lines.
4. Make the smallest complete edit. Do not rewrite the whole file.
5. After editing, read the changed lines again, then compile.
6. If an edit fails, re-read the file. Do not retry the same text or guess.

## C macros
- Treat a multi-line macro as ONE unit. Replace it all, from `#define` to its last line.
- Every line except the last ends with `\`. The last line has none.
- Nothing may follow `\`, not even a space.
- Never use `//` inside a multi-line macro: it swallows the following lines. Use `/* */`.
- No `#if`, `#define` or `#include` inside a macro body.
- Do not realign the backslashes of lines you are not changing, unless the whole macro is being replaced.
- Put parentheses around each parameter use and around the whole expression.
- Wrap multiple statements in `do { ... } while (0)` with no semicolon after it.
- Arguments may be evaluated more than once. Do not pass `i++` or calls with side effects.
- `#x` and `x##y` do not expand `x` first. Use a second helper macro if expansion is needed.

Correct:

```c
#define SWAP_INT(a, b)      \
    do {                    \
        int tmp_ = (a);     \
        (a) = (b);          \
        (b) = tmp_;         \
    } while (0)
```

## Escaping
- If tool arguments are JSON, write one file backslash as `\\` and a newline as `\n`.
- If tool arguments are raw text, write `\` exactly as it appears in the file.
- After the first edit, read the file to confirm which applies.
- In a shell, write code with a quoted heredoc so nothing is altered: `cat > file.h << 'EOF'`
- Do not use `sed` or `echo` for multi-line macros.

## Checks
- Space after a backslash (should print nothing): `grep -nE '\\[[:space:]]+$' file.h`
- Show tabs and line endings: `sed -n '10,20p' file.h | cat -A` (`^I` is a tab, `^M` is CRLF)
- Compile: `gcc -Wall -Wextra -fsyntax-only file.c`
- See the expansion: `gcc -E -P file.c`
