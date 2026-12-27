/*
 * arraylist.h
 *
 * Dynamic array interface.
 *
 * This implementation makes use of the `hidden header` method by
 * storing metadata in a memory block right before the the first item.
 * Hence, using functions from this module for anything but arraylists allocated
 * with the provided constructors will cause *undefined behaviour*.
 *
 * The API Achieves generics like behaviour through the use of token pasting by
 * macros, it exchanges code length for simplicity and compile time type
 * checking.
 *
 * "arraylists" are *non owning*, it is responsability of the
 * caller to free eventual allocated items.
 *
 * **On error codes**:
 *
 * In functions which do not have a useful return value, a generic error
 * code of integer type will be returned instead.
 * On the other hand, if they do have a return value, and it is of generic `T`
 * type, a zero-initiated value of that type is returned.
 * In such cases, an out parameter signaling error status is required.
 *
 * Generic failure indicators:
 * - ARRAYLIST_FAIL (0)
 * - ARRAYLIST_OK (1)
 *
 * If a function is instead expected to return a `size_t` type, a
 * failure can be identified by comparing the return value with the largest
 * possible representable number by that type:
 *
 * `size_t` failure indicator:
 * - ARRAYLIST_SIZEFAIL
 */

#ifndef FCL_ARRAYLIST_H
#define FCL_ARRAYLIST_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ARRAYLIST_INIT_CAPACITY 32
#define ARRAYLIST_GROWTH_FACTOR 2
#define ARRAYLIST_MAXSIZE (SIZE_MAX >> 1)
#define ARRAYLIST_PRINTBUF 256

#define ARRAYLIST_FAIL 0
#define ARRAYLIST_OK 1
#define ARRAYLIST_SIZEFAIL SIZE_MAX
#define ARRAYLIST_TYPEFAIL(T) ((T){0})

#ifdef FCL_ARRAYLIST_IMPL

#define al_foreach(item, array)                                                \
  for ((item) = (array); (item) < (array) + al_length(array); (item)++)

#define al_iforeach(i, array)                                                  \
  for ((i) = 0; (i) < al_length(array); (i)++)

#define fcl_log(message)                                                       \
  (fprintf(stderr, "line %d, %s: %s\n", __LINE__, __func__, message))

#define alH_maxcap(T) ((ARRAYLIST_MAXSIZE - sizeof(al_head)) / sizeof(T))

#define fcl_nullguard(pointer, message, errcode)                               \
  do {                                                                         \
    if (pointer == NULL) {                                                     \
      fcl_log(message);                                                        \
      return errcode;                                                          \
    }                                                                          \
  } while (0)

#define __alI_skiphead(head) ((void *)((al_head *)(head) + 1))
#define __alI_gethead(array) ((al_head *)(array) - 1)

typedef struct fcl_al_head {
  size_t length, capacity;
} al_head;

/*
 * Simply returns error `code` if `AL_ENABLE_TESTS` is defined, else aborts
 * the program.
 */
static inline int alH_fail(int code) {
#ifndef AL_ENABLE_TESTS
  exit(EXIT_FAILURE);
#endif
  return code;
}

/*
 * Returns the current length of an arraylist, `ARRAYLIST_SIZEFAIL` in case of failure.
 */
static inline size_t al_length(const void *array) {
  fcl_nullguard(array, "NULL pointer", ARRAYLIST_SIZEFAIL);
  return __alI_gethead(array)->length;
}

/*
 * Returns the capacity of an arraylist, `ARRAYLIST_SIZEFAIL` in case of failure.
 */
static inline size_t al_capacity(const void *array) {
  fcl_nullguard(array, "NULL pointer", ARRAYLIST_SIZEFAIL);
  return __alI_gethead(array)->capacity;
}

/*
 * Free an arraylist allocated with either `al_new()` or `al_empty()`.
 *
 * NOTE: "arraylists" are *non owning*, it is responsability of the
 * caller to free eventual allocated items.
 * Returns generic error codes `ARRAYLIST_OK` / `ARRAYLIST_FAIL`.
 */
static inline int al_free(void *array) {
  fcl_nullguard(array, "NULL pointer", ARRAYLIST_FAIL);
  free(__alI_gethead(array));
  return ARRAYLIST_OK;
}

/*
 * Set items from `start` to `end` to `c`.
 */
static inline void alH_set(void *array, int c, size_t start, size_t end,
                           size_t size) {
  memset((char *)array + (start * size), c, (end - start) * size);
}

#define ARRAYLIST_DEFINE(name, T)                                              \
                                                                               \
  /*                                                                           \
   * Allocate an empty arraylist of a specified `capacity`.                    \
   *                                                                           \
   * Returns `NULL` in case of failure.                                        \
   */                                                                          \
  static T *al_new_##name(size_t capacity) {                                   \
    if (capacity >= alH_maxcap(T)) {                                           \
      fcl_log("`capacity` exceeds maximum capacity");                          \
      return NULL;                                                             \
    }                                                                          \
                                                                               \
    capacity = capacity == 0 ? ARRAYLIST_INIT_CAPACITY : capacity;             \
    al_head *head =                                                            \
        (al_head *)malloc(sizeof(al_head) + (capacity * sizeof(T)));           \
    if (!head) {                                                               \
      fcl_log("cannot allocate memory");                                       \
      return NULL;                                                             \
    }                                                                          \
    head->capacity = capacity;                                                 \
    head->length = 0;                                                          \
                                                                               \
    return (T *)__alI_skiphead(head);                                          \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Allocate an empty arraylist of `ARRAYLIST_INIT_CAPACITY`.                 \
   *                                                                           \
   * Returns `NULL` in case of failure.                                        \
   */                                                                          \
  static inline T *al_empty_##name() { return al_new_##name(0); }              \
                                                                               \
  /*                                                                           \
   * Resize the capacity of an arraylist by the specified amount.              \
   *                                                                           \
   * Shrinking the arraylist will permanently delete (if present) all items    \
   * past the new decrased capacity.                                           \
   *                                                                           \
   * Passing in 0 as `capacity` will set the new capacity to                   \
   * `ARRAYLIST_INIT_CAPACITY`.                                                \
   *                                                                           \
   * Returns generic error codes `ARRAYLIST_OK` / `ARRAYLIST_FAIL`.            \
   */                                                                          \
  static int al_resize_##name(T *arrptr[], size_t capacity) {                  \
    fcl_nullguard(arrptr, "NULL pointer", ARRAYLIST_FAIL);                     \
    fcl_nullguard(*arrptr, "pointer to array points to NULL", ARRAYLIST_FAIL); \
                                                                               \
    if (capacity >= alH_maxcap(T)) {                                           \
      fcl_log("`capacity` exceeds maximum capacity");                          \
      return ARRAYLIST_FAIL;                                                   \
    }                                                                          \
    al_head *head = __alI_gethead(*arrptr), *new_head;                         \
    size_t oldlen = head->length;                                              \
                                                                               \
    capacity = (capacity == 0) ? ARRAYLIST_INIT_CAPACITY : capacity;           \
    new_head =                                                                 \
        (al_head *)realloc(head, sizeof(al_head) + sizeof(T) * capacity);      \
    if (!new_head) {                                                           \
      fcl_log("Reallocation failed");                                          \
      return alH_fail(ARRAYLIST_FAIL);                                         \
    }                                                                          \
                                                                               \
    new_head->capacity = capacity;                                             \
    new_head->length = (capacity < oldlen) ? capacity : oldlen;                \
                                                                               \
    *arrptr = (T *)__alI_skiphead(new_head);                                   \
    alH_set(*arrptr, 0, al_length(*arrptr), al_capacity(*arrptr), sizeof(T));  \
    return ARRAYLIST_OK;                                                       \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Increase the capacity of an arraylist by `ARRAYLIST_GROWTH_FACTOR`.       \
   *                                                                           \
   * Returns generic error codes `ARRAYLIST_OK` / `ARRAYLIST_FAIL`.            \
   */                                                                          \
  static int al_grow_##name(T *arrptr[]) {                                     \
    fcl_nullguard(arrptr, "NULL pointer", ARRAYLIST_FAIL);                     \
    fcl_nullguard(*arrptr, "pointer to array points to NULL", ARRAYLIST_FAIL); \
    if (alH_maxcap(T) / ARRAYLIST_GROWTH_FACTOR <=                             \
        __alI_gethead(*arrptr)->capacity) {                                    \
      fcl_log("arraylist cannot grow further");                                \
      return ARRAYLIST_FAIL;                                                   \
    }                                                                          \
    return al_resize_##name(arrptr, __alI_gethead(*arrptr)->capacity *         \
                                        ARRAYLIST_GROWTH_FACTOR);              \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Append the specified `item` to the tail of the arraylist.                 \
   *                                                                           \
   * Returns generic error codes `ARRAYLIST_OK` / `ARRAYLIST_FAIL`.            \
   */                                                                          \
  static int al_push_##name(T *arrptr[], const T item) {                       \
    fcl_nullguard(arrptr, "NULL pointer", ARRAYLIST_FAIL);                     \
    fcl_nullguard(*arrptr, "pointer to array points to NULL", ARRAYLIST_FAIL); \
                                                                               \
    T *array = *arrptr;                                                        \
                                                                               \
    al_head *head = __alI_gethead(array);                                      \
    if (head->length + 1 >= alH_maxcap(T)) {                                   \
      fcl_log("array reached maximum capacity");                               \
      return ARRAYLIST_FAIL;                                                   \
    }                                                                          \
                                                                               \
    if (head->length >= head->capacity) {                                      \
      if (al_grow_##name(arrptr) != ARRAYLIST_OK)                              \
        return ARRAYLIST_FAIL;                                                 \
      array = *arrptr;                                                         \
    }                                                                          \
                                                                               \
    array[__alI_gethead(array)->length++] = (T)item;                           \
                                                                               \
    return ARRAYLIST_OK;                                                       \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Insert the specified `item` at `index`, automatically shifting            \
   * all items.                                                                \
   *                                                                           \
   * Returns generic error codes `ARRAYLIST_OK` / `ARRAYLIST_FAIL`.            \
   */                                                                          \
  static int al_insert_##name(T *arrptr[], size_t index, const T item) {       \
    fcl_nullguard(arrptr, "NULL pointer", ARRAYLIST_FAIL);                     \
    fcl_nullguard(*arrptr, "pointer to array points to NULL", ARRAYLIST_FAIL); \
                                                                               \
    T *arr = *arrptr;                                                          \
    if (index > al_length(arr)) {                                              \
      fcl_log("`index` exceeds arraylist length");                             \
      return ARRAYLIST_FAIL;                                                   \
    }                                                                          \
    if (al_push_##name(arrptr, item) != ARRAYLIST_OK)                          \
      return ARRAYLIST_FAIL;                                                   \
                                                                               \
    memmove(&arr[index + 1], &arr[index],                                      \
            sizeof(T) * (al_length(arr) - index));                             \
    arr[index] = (T)item;                                                      \
    return ARRAYLIST_OK;                                                       \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Return the index of the `item` if found.                                  \
   *                                                                           \
   * This function accepts a comparator callback, it can be set to `NULL` for  \
   * plain value comparison.                                                   \
   *                                                                           \
   * Returns `ARRAYLIST_SIZEFAIL` in case of failure or item not found.        \
   */                                                                          \
  static size_t al_contains_##name(T array[], const T item,                    \
                                   int (*cmp)(const T a, const T b)) {         \
    fcl_nullguard(array, "NULL pointer", ARRAYLIST_SIZEFAIL);                  \
                                                                               \
    size_t length = al_length(array);                                          \
    for (size_t i = 0; i < length; i++) {                                      \
      int found = (cmp == NULL) ? memcmp(&array[i], &item, sizeof(T)) == 0     \
                                : cmp(array[i], item) == 0;                    \
      if (found) {                                                             \
        return i;                                                              \
      }                                                                        \
    }                                                                          \
    return ARRAYLIST_SIZEFAIL;                                                 \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Remove and returns the item at the specified `index`.                     \
   *                                                                           \
   * Returns `ARRAYLIST_TYPEFAIL(T)` if no item was found or in                \
   * case an error was encountered.                                            \
   */                                                                          \
  static inline T al_rmat_##name(T array[], size_t index, int *code) {         \
    if (array == NULL || code == NULL) {                                       \
      fcl_log("NULL pointer");                                                 \
      return ARRAYLIST_TYPEFAIL(T);                                            \
    }                                                                          \
                                                                               \
    if (index >= al_length(array)) {                                           \
      fcl_log("`index` exceeds array length");                                 \
      *code = ARRAYLIST_FAIL;                                                  \
      return ARRAYLIST_TYPEFAIL(T);                                            \
    }                                                                          \
                                                                               \
    T removed = array[index];                                                  \
    memmove(&array[index], &array[index + 1],                                  \
            sizeof(T) * (al_length(array) - index));                           \
    memset(array + al_length(array) - 1, 0, sizeof(T));                        \
    __alI_gethead(array)->length--;                                            \
                                                                               \
    *code = ARRAYLIST_OK;                                                      \
    return removed;                                                            \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Remove and returns the first instance of the specified `item` in the      \
   * arraylist.                                                                \
   *                                                                           \
   * This function accepts a comparator callback, it can be set to `NULL` for  \
   * plain value comparison.                                                   \
   *                                                                           \
   * Returns `ARRAYLIST_TYPEFAIL(T)` if no item was                            \
   * found or in case an error was encountered.                                \
   */                                                                          \
  static T al_rm_##name(T array[], const T item,                               \
                        int (*cmp)(const T a, const T b), int *code) {         \
    if (array == NULL || code == NULL) {                                       \
      fcl_log("NULL pointer");                                                 \
      return ARRAYLIST_TYPEFAIL(T);                                            \
    }                                                                          \
                                                                               \
    size_t index = al_contains_##name(array, item, cmp);                       \
    if (index == ARRAYLIST_SIZEFAIL) {                                         \
      *code = ARRAYLIST_FAIL;                                                  \
      return ARRAYLIST_TYPEFAIL(T);                                            \
    }                                                                          \
                                                                               \
    *code = ARRAYLIST_OK;                                                      \
    return al_rmat_##name(array, index, code);                                 \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Remove all instances of the specified `item` in the arraylist.            \
   *                                                                           \
   * This function accepts a comparator callback, it can be set to `NULL` for  \
   * plain value comparison.                                                   \
   *                                                                           \
   * Returns the number of removed items.                                      \
   */                                                                          \
  static int al_rmall_##name(T array[], const T item,                          \
                             int (*cmp)(const T a, const T b)) {               \
    fcl_nullguard(array, "NULL pointer", ARRAYLIST_FAIL);                      \
                                                                               \
    size_t removed = 0, i = 0;                                                 \
    while (i < al_length(array)) {                                             \
      int found = (cmp == NULL) ? memcmp(&array[i], &item, sizeof(T)) == 0     \
                                : cmp(array[i], item) == 0;                    \
      if (found) {                                                             \
        size_t n_found = 1;                                                    \
        for (size_t j = i; j + 1 < al_length(array); j++) {                    \
          int found_adjacent = (cmp == NULL) ? memcmp(&array[i + n_found],     \
                                                      &item, sizeof(T)) == 0   \
                                             : cmp(array[i + 1], item) == 0;   \
          if (found_adjacent)                                                  \
            n_found++;                                                         \
          else                                                                 \
            break;                                                             \
        }                                                                      \
                                                                               \
        size_t remaining = (al_length(array) - i - n_found);                   \
        memmove(&array[i], &array[i + n_found], sizeof(T) * remaining);        \
        __alI_gethead(array)->length -= n_found;                               \
        removed += n_found;                                                    \
      } else                                                                   \
        i++;                                                                   \
    }                                                                          \
    alH_set(array, 0, al_length(array), al_length(array) + removed,            \
            sizeof(T));                                                        \
    return removed;                                                            \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Remove and returns last item in the arraylist.                            \
   *                                                                           \
   * Returns `ARRAYLIST_TYPEFAIL(T)` in case of error.                         \
   */                                                                          \
  static inline T al_pop_##name(T array[], int *code) {                        \
    if (array == NULL || code == NULL) {                                       \
      fcl_log("NULL pointer");                                                 \
      return ARRAYLIST_TYPEFAIL(T);                                            \
    }                                                                          \
    if (al_length(array) == 0) {                                               \
      fcl_log("array is empty");                                               \
      *code = ARRAYLIST_FAIL;                                                  \
      return ARRAYLIST_TYPEFAIL(T);                                            \
    }                                                                          \
                                                                               \
    *code = ARRAYLIST_OK;                                                      \
    return al_rmat_##name(array, al_length(array) - 1, code);                  \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Print the contents of an arraylist, followed by a newline separator.      \
   *                                                                           \
   * Callback `int to_string(char* buf, size_t size, const T item)` should     \
   * write the string representation of a single item (max size                \
   * `ARRAYLIST_PRINTBUF`) to the buffer `buf`.                                \
   *                                                                           \
   * Returns generic error codes `ARRAYLIST_OK` / `ARRAYLIST_FAIL`.            \
   */                                                                          \
  static int al_print_##name(                                                  \
      T array[], int (*to_string)(char *buf, size_t size, const T item)) {     \
    fcl_nullguard(array, "NULL pointer", ARRAYLIST_FAIL);                      \
                                                                               \
    al_head *head = __alI_gethead(array);                                      \
    char buffer[ARRAYLIST_PRINTBUF] = "\0";                                    \
    printf("{ ");                                                              \
    for (size_t i = 0; i < head->length; i++) {                                \
      int printed =                                                            \
          (to_string == NULL)                                                  \
              ? snprintf(buffer, ARRAYLIST_PRINTBUF, "%s: %p", #T, &array[i])  \
              : to_string(buffer, ARRAYLIST_PRINTBUF, array[i]);               \
      if (printed < 0) {                                                       \
        fcl_log("string conversion failed");                                   \
        return ARRAYLIST_FAIL;                                                 \
      }                                                                        \
      if (printed >= ARRAYLIST_PRINTBUF) {                                     \
        fcl_log(                                                               \
            "output truncated, maximum size allowed `ARRAYLIST_PRINTBUF`");    \
        return ARRAYLIST_FAIL;                                                 \
      }                                                                        \
                                                                               \
      if (i == head->length - 1) {                                             \
        printf("%s }\n", buffer);                                              \
      } else {                                                                 \
        printf("%s, ", buffer);                                                \
      }                                                                        \
    }                                                                          \
                                                                               \
    return ARRAYLIST_OK;                                                       \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Clear every item in the arraylist.                                        \
   *                                                                           \
   * Returns generic error codes `ARRAYLIST_OK` / `ARRAYLIST_FAIL`.            \
   */                                                                          \
  static inline int al_clear_##name(T array[]) {                               \
    fcl_nullguard(array, "NULL pointer", ARRAYLIST_FAIL);                      \
    alH_set(array, 0, 0, al_length(array), sizeof(T));                         \
    __alI_gethead(array)->length = 0;                                          \
    return ARRAYLIST_OK;                                                       \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Return a shallow copy of `array` or `NULL` in case of failure.            \
   */                                                                          \
  static T *al_copy_##name(T array[]) {                                        \
    fcl_nullguard(array, "NULL pointer", NULL);                                \
                                                                               \
    T *copy = al_new_##name(al_capacity(array));                               \
    if (!copy) {                                                               \
      return NULL;                                                             \
    }                                                                          \
    __alI_gethead(copy)->length = __alI_gethead(array)->length;                \
    for (size_t i = 0; i < al_length(array); i++)                              \
      copy[i] = array[i];                                                      \
                                                                               \
    return copy;                                                               \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Swap two items in the `array`.                                            \
   *                                                                           \
   * Returns generic error codes `ARRAYLIST_OK` / `ARRAYLIST_FAIL`.            \
   */                                                                          \
  static int al_swap_##name(T array[], size_t a, size_t b) {                   \
    fcl_nullguard(array, "NULL pointer", ARRAYLIST_FAIL);                      \
                                                                               \
    if (a >= al_length(array)) {                                               \
      fcl_log("index `a` out of bounds");                                      \
      return ARRAYLIST_FAIL;                                                   \
    }                                                                          \
    if (b >= al_length(array)) {                                               \
      fcl_log("index `b` out of bounds");                                      \
      return ARRAYLIST_FAIL;                                                   \
    }                                                                          \
                                                                               \
    T tmp = array[a];                                                          \
    array[a] = array[b];                                                       \
    array[b] = tmp;                                                            \
                                                                               \
    return ARRAYLIST_OK;                                                       \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Create a new arraylist from a slice of `arr`.                             \
   *                                                                           \
   * `arr` can be another arraylist or a native array.                         \
   *                                                                           \
   * Returns `NULL` in case of failure.                                        \
   */                                                                          \
  static T* al_slice_##name(const T arr[], int start, int end) {               \
    fcl_nullguard(arr, "NULL pointer", NULL);                                  \
                                                                               \
    T* res = al_empty_##name();                                                \
    for (int i = start; i < end; i++) {                                        \
      al_push_##name(&res, arr[i]);                                            \
    }                                                                          \
    return res;                                                                \
  }                                                                            

#endif // FCL_ARRAYLIST_IMPL

#endif // FCL_ARRAYLIST_H
