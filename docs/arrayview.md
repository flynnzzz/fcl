# ArrayView (`arrayview.h`)

ArrayView is a generic, type-safe and non-owning dynamic array interface. Implementation is enabled by defining `FCL_ARRAYVIEW_IMPL` before including the header. The API achieves generic behavior through token pasting macros, which trades code length for simplicity and compile-time type checking.

## Constants


| Macro | Description |
|---|---|
| `ARRAYVIEW_FAIL` | Failure return code (`0`). |
| `ARRAYVIEW_OK` | Success return code (`1`). |
| `ARRAYVIEW_SIZEFAIL` | Size failure indicator (`SIZE_MAX`). |
| `ARRAYVIEW_INIT_CAPACITY` | Initial capacity for new arrays (`32`). |
| `ARRAYVIEW_GROWTH_FACTOR` | Capacity multiplier when growing (`2`). |
| `ARRAYVIEW_MAXSIZE` | Maximum array size (`SIZE_MAX / 2`). |
| `ARRAYVIEW_PRINTBUF` | Print buffer size (`256`). |


### Type generic failure

- `ARRAYVIEW_TYPEFAIL(T)` — Zero-initialized value of type `T` used as generic error indicator.


## Initialization

- `av_new_<name>(capacity)` — Allocate an empty arrayview of the specified `capacity`. Returns `NULL` in case of failure.
  - Passing `0` capacity initializes with `ARRAYVIEW_INIT_CAPACITY`.
  - **Warning:** Large capacity values may exceed maximum capacity.
- `av_empty_<name>()` — Allocate an empty arrayview with initial capacity (`ARRAYVIEW_INIT_CAPACITY`). Shorthand for creating a new, empty arrayview.

## Destruction

- `av_free(array)` — Free an arrayview allocated with either `av_new()` or `av_empty()`.
  - **NOTE:** ArrayViews are *non-owning*; it is the responsibility of the caller to free eventual allocated items stored within the array.
  - Returns generic error codes `ARRAYVIEW_OK` / `ARRAYVIEW_FAIL`.

## Resizing and Capacity Management

- `av_resize_<name>(array, capacity)` — Resize the capacity of an arrayview by the specified amount.
  - Shrinking the arrayview will 'delete' (if present) all items past the new decreased capacity.
  - Passing in `0` as `capacity` will set the new capacity to `ARRAYVIEW_INIT_CAPACITY`.
  - Returns generic error codes `ARRAYVIEW_OK` / `ARRAYVIEW_FAIL`.
- `av_grow_<name>(array)` — Increase the capacity of an arrayview by `ARRAYVIEW_GROWTH_FACTOR`.
  - Returns generic error codes `ARRAYVIEW_OK` / `ARRAYVIEW_FAIL`.

## Insertion Operations

- `av_push_<name>(array, item)` — Append the specified `item` to the tail of the arrayview.
  - Automatically grows capacity when needed.
  - Returns generic error codes `ARRAYVIEW_OK` / `ARRAYVIEW_FAIL`.
- `av_insert_<name>(array, index, item)` — Insert the specified `item` at `index`, automatically shifting all items after it.
  - The `index` must be within bounds (`0` to `length`).
  - Returns generic error codes `ARRAYVIEW_OK` / `ARRAYVIEW_FAIL`.

## Removal Operations

- `av_rmat_<name>(array, index, code)` — Remove and return the item at the specified `index`.
  - Returns `ARRAYVIEW_TYPEFAIL(T)` if no item was found or in case an error was encountered.
  - Use the `code` output parameter to check for errors.
- `av_rm_<name>(array, item, cmp, code)` — Remove and return the first instance of the specified `item` in the arrayview.
  - Accepts a comparator callback (`cmp`), which can be set to `NULL` for plain value comparison.
  - Returns `ARRAYVIEW_TYPEFAIL(T)` if no item was found or in case an error was encountered.
- `av_rmall_<name>(array, item, cmp)` — Remove all instances of the specified `item` in the arrayview.
  - Accepts a comparator callback (`cmp`), which can be set to `NULL` for plain value comparison.
  - Returns the number of removed items.

## Pop Operation

- `av_pop_<name>(array, code)` — Remove and return the last item in the arrayview.
  - Returns `ARRAYVIEW_TYPEFAIL(T)` in case of error (empty array).
  - Use the `code` output parameter to check for errors.

## Content Access

- `av_length(array)` — Returns the current length of an arrayview, `ARRAYVIEW_SIZEFAIL` in case of failure.
- `av_capacity(array)` — Returns the capacity of an arrayview, `ARRAYVIEW_SIZEFAIL` in case of failure.


### Iteration Macros

- `av_foreach(item, array)` — Iterate over items: `for (item : array)`.
- `av_iforeach(i, array)` — Iterate with index: `for (i = 0; i < length; i++)`.

## Search Operations

- `av_contains_<name>(array, item, cmp)` — Return the index of the `item` if found.
  - Accepts a comparator callback (`cmp`), which can be set to `NULL` for plain value comparison using `memcmp`.
  - Returns `ARRAYVIEW_SIZEFAIL` in case of failure or item not found.

## Copy and Swap Operations

- `av_copy_<name>(array)` — Return a shallow copy of `array` with the same capacity. Returns `NULL` in case of failure.
- `av_swap_<name>(array, a, b)` — Swap two items at indices `a` and `b` in the array.
  - Returns generic error codes `ARRAYVIEW_OK` / `ARRAYVIEW_FAIL`.

## Printing and Visualization

- `av_print_<name>(array, to_string)` — Print the contents of an arrayview, followed by a newline separator.
  - Callback `int to_string(char *buf, size_t size, const T item)` should write the string representation of a single item (max size `ARRAYVIEW_PRINTBUF`) to the buffer `buf`.
  - Returns generic error codes `ARRAYVIEW_OK` / `ARRAYVIEW_FAIL`.

## Clear Operations

- `av_clear_<name>(array)` — Clear every item in the arrayview (set to zero-initialization). Returns generic error codes `ARRAYVIEW_OK` / `ARRAYVIEW_FAIL`.

## Slicing

- `av_slice_<name>(array, start, end)` — Create a new arrayview from a slice of `arr`.
  - `arr` can be another arrayview or a native array.
  - Returns `NULL` in case of failure.

## Allocator interface

Heap allocation with `malloc` is the default and only option for now.

## Error Handling

- Functions without useful return values return `ARRAYVIEW_FAIL (0)` / `ARRAYVIEW_OK (1)`.
- Functions returning `size_t` return `ARRAYVIEW_SIZEFAIL` (`SIZE_MAX`) on error.
- Functions returning `T` return zero-initiated value (`ARRAYVIEW_TYPEFAIL(T)`) on failure.

## Caveats

- ArrayViews use the "hidden header" method, storing metadata (`length`, `capacity`) in a memory block right before the first item. Using functions from this module for anything other than arrayviews allocated with the provided constructors will cause **undefined behaviour**.
- Since arrayviews are non-owning, it is the caller's responsibility to free items stored within the arrayview before calling `av_free()`.
