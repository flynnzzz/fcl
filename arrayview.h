/*
 * arrayview.h
 *
 * Dynamic, non owning array interface.
 *
 * This implementation makes use of the `hidden header` method by
 * storing metadata in a memory block right before the the first item.
 * Hence, using functions from this module for anything but arrayviews allocated
 * with the provided constructors will cause *undefined behaviour*.
 *
 * The API Achieves generics like behaviour through the use of token pasting by
 * macros, it exchanges code length for simplicity and compile time type
 * checking.
 *
 * "arrayviews" are *non-owning*, it is responsibility of the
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
 * - ARRAYVIEW_FAIL (0)
 * - ARRAYVIEW_OK (1)
 *
 * If a function is instead expected to return a `size_t` type, a
 * failure can be identified by comparing the return value with the largest
 * possible representable number by that type:
 *
 * `size_t` failure indicator:
 * - ARRAYVIEW_SIZEFAIL
 */

#ifndef FCL_ARRAYVIEW_H
#define FCL_ARRAYVIEW_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ARRAYVIEW_INIT_CAPACITY 32
#define ARRAYVIEW_GROWTH_FACTOR 2
#define ARRAYVIEW_MAXSIZE (SIZE_MAX >> 1)
#define ARRAYVIEW_PRINTBUF 256

#define ARRAYVIEW_FAIL 0
#define ARRAYVIEW_OK 1
#define ARRAYVIEW_SIZEFAIL SIZE_MAX
#define ARRAYVIEW_TYPEFAIL(T) ((T){0})

#ifdef FCL_ARRAYVIEW_IMPL

#define av_foreach(item, array)                                                \
  for ((item) = (array); (item) < (array) + av_length(array); (item)++)

#define av_iforeach(i, array)                                                  \
  for ((i) = 0; (i) < av_length(array); (i)++)

#define fcl_log(message)                                                       \
  (fprintf(stderr, "line %d, %s: %s\n", __LINE__, __func__, message))

#define avH_maxcap(T) ((ARRAYVIEW_MAXSIZE - sizeof(av_head)) / sizeof(T))

#define fcl_nullguard(pointer, message, errcode)                               \
  do {                                                                         \
    if (pointer == NULL) {                                                     \
      fcl_log(message);                                                        \
      return errcode;                                                          \
    }                                                                          \
  } while (0)

#define __avI_skiphead(head) ((void *)((av_head *)(head) + 1))
#define __avI_gethead(array) ((av_head *)(array) - 1)

typedef struct fcl_av_head {
  size_t length, capacity;
} av_head;

/*
 * Simply returns error `code` if `AL_ENABLE_TESTS` is defined, else aborts
 * the program.
 */
static inline int avH_fail(int code) {
#ifndef AL_ENABLE_TESTS
  exit(EXIT_FAILURE);
#endif
  return code;
}

/*
 * Returns the current length of an arrayview, `ARRAYVIEW_SIZEFAIL` in case of failure.
 */
static inline size_t av_length(const void *array) {
  fcl_nullguard(array, "NULL pointer", ARRAYVIEW_SIZEFAIL);
  return __avI_gethead(array)->length;
}

/*
 * Returns the capacity of an arrayview, `ARRAYVIEW_SIZEFAIL` in case of failure.
 */
static inline size_t av_capacity(const void *array) {
  fcl_nullguard(array, "NULL pointer", ARRAYVIEW_SIZEFAIL);
  return __avI_gethead(array)->capacity;
}

/*
 * Free an arrayview allocated with either `av_new()` or `av_empty()`.
 *
 * NOTE: "arrayviews" are *non owning*, it is responsibility of the
 * caller to free eventual allocated items.
 * Returns generic error codes `ARRAYVIEW_OK` / `ARRAYVIEW_FAIL`.
 */
static inline int av_free(void *array) {
  fcl_nullguard(array, "NULL pointer", ARRAYVIEW_FAIL);
  free(__avI_gethead(array));
  return ARRAYVIEW_OK;
}

/*
 * Set items from `start` to `end` to `c`.
 */
static inline void avH_set(void *array, int c, size_t start, size_t end,
                           size_t size) {
  memset((char *)array + (start * size), c, (end - start) * size);
}

#define ARRAYVIEW_DEFINE(name, T)                                              \
                                                                               \
  /*                                                                           \
   * Allocate an empty arrayview of a specified `capacity`.                    \
   *                                                                           \
   * Returns `NULL` in case of failure.                                        \
   */                                                                          \
  static T *av_new_##name(size_t capacity) {                                   \
    if (capacity >= avH_maxcap(T)) {                                           \
      fcl_log("`capacity` exceeds maximum capacity");                          \
      return NULL;                                                             \
    }                                                                          \
                                                                               \
    capacity = capacity == 0 ? ARRAYVIEW_INIT_CAPACITY : capacity;             \
    av_head *head =                                                            \
        (av_head *)malloc(sizeof(av_head) + (capacity * sizeof(T)));           \
    if (!head) {                                                               \
      fcl_log("cannot allocate memory");                                       \
      return NULL;                                                             \
    }                                                                          \
    head->capacity = capacity;                                                 \
    head->length = 0;                                                          \
                                                                               \
    return (T *)__avI_skiphead(head);                                          \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Allocate an empty arrayview of `ARRAYVIEW_INIT_CAPACITY`.                 \
   *                                                                           \
   * Returns `NULL` in case of failure.                                        \
   */                                                                          \
  static inline T *av_empty_##name() { return av_new_##name(0); }              \
                                                                               \
  /*                                                                           \
   * Resize the capacity of an arrayview by the specified amount.              \
   *                                                                           \
   * Shrinking the arrayview will permanently delete (if present) all items    \
   * past the new decrased capacity.                                           \
   *                                                                           \
   * Passing in 0 as `capacity` will set the new capacity to                   \
   * `ARRAYVIEW_INIT_CAPACITY`.                                                \
   *                                                                           \
   * Returns generic error codes `ARRAYVIEW_OK` / `ARRAYVIEW_FAIL`.            \
   */                                                                          \
  static int av_resize_##name(T *arrptr[], size_t capacity) {                  \
    fcl_nullguard(arrptr, "NULL pointer", ARRAYVIEW_FAIL);                     \
    fcl_nullguard(*arrptr, "pointer to array points to NULL", ARRAYVIEW_FAIL); \
                                                                               \
    if (capacity >= avH_maxcap(T)) {                                           \
      fcl_log("`capacity` exceeds maximum capacity");                          \
      return ARRAYVIEW_FAIL;                                                   \
    }                                                                          \
    av_head *head = __avI_gethead(*arrptr), *new_head;                         \
    size_t oldlen = head->length;                                              \
                                                                               \
    capacity = (capacity == 0) ? ARRAYVIEW_INIT_CAPACITY : capacity;           \
    new_head =                                                                 \
        (av_head *)realloc(head, sizeof(av_head) + sizeof(T) * capacity);      \
    if (!new_head) {                                                           \
      fcl_log("Reallocation failed");                                          \
      return avH_fail(ARRAYVIEW_FAIL);                                         \
    }                                                                          \
                                                                               \
    new_head->capacity = capacity;                                             \
    new_head->length = (capacity < oldlen) ? capacity : oldlen;                \
                                                                               \
    *arrptr = (T *)__avI_skiphead(new_head);                                   \
    avH_set(*arrptr, 0, av_length(*arrptr), av_capacity(*arrptr), sizeof(T));  \
    return ARRAYVIEW_OK;                                                       \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Increase the capacity of an arrayview by `ARRAYVIEW_GROWTH_FACTOR`.       \
   *                                                                           \
   * Returns generic error codes `ARRAYVIEW_OK` / `ARRAYVIEW_FAIL`.            \
   */                                                                          \
  static int av_grow_##name(T *arrptr[]) {                                     \
    fcl_nullguard(arrptr, "NULL pointer", ARRAYVIEW_FAIL);                     \
    fcl_nullguard(*arrptr, "pointer to array points to NULL", ARRAYVIEW_FAIL); \
    if (avH_maxcap(T) / ARRAYVIEW_GROWTH_FACTOR <=                             \
        __avI_gethead(*arrptr)->capacity) {                                    \
      fcl_log("arrayview cannot grow further");                                \
      return ARRAYVIEW_FAIL;                                                   \
    }                                                                          \
    return av_resize_##name(arrptr, __avI_gethead(*arrptr)->capacity *         \
                                        ARRAYVIEW_GROWTH_FACTOR);              \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Append the specified `item` to the tail of the arrayview.                 \
   *                                                                           \
   * Returns generic error codes `ARRAYVIEW_OK` / `ARRAYVIEW_FAIL`.            \
   */                                                                          \
  static int av_push_##name(T *arrptr[], const T item) {                       \
    fcl_nullguard(arrptr, "NULL pointer", ARRAYVIEW_FAIL);                     \
    fcl_nullguard(*arrptr, "pointer to array points to NULL", ARRAYVIEW_FAIL); \
                                                                               \
    T *array = *arrptr;                                                        \
                                                                               \
    av_head *head = __avI_gethead(array);                                      \
    if (head->length + 1 >= avH_maxcap(T)) {                                   \
      fcl_log("array reached maximum capacity");                               \
      return ARRAYVIEW_FAIL;                                                   \
    }                                                                          \
                                                                               \
    if (head->length >= head->capacity) {                                      \
      if (av_grow_##name(arrptr) != ARRAYVIEW_OK)                              \
        return ARRAYVIEW_FAIL;                                                 \
      array = *arrptr;                                                         \
    }                                                                          \
                                                                               \
    array[__avI_gethead(array)->length++] = (T)item;                           \
                                                                               \
    return ARRAYVIEW_OK;                                                       \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Insert the specified `item` at `index`, automatically shifting            \
   * all items.                                                                \
   *                                                                           \
   * Returns generic error codes `ARRAYVIEW_OK` / `ARRAYVIEW_FAIL`.            \
   */                                                                          \
  static int av_insert_##name(T *arrptr[], size_t index, const T item) {       \
    fcl_nullguard(arrptr, "NULL pointer", ARRAYVIEW_FAIL);                     \
    fcl_nullguard(*arrptr, "pointer to array points to NULL", ARRAYVIEW_FAIL); \
                                                                               \
    T *arr = *arrptr;                                                          \
    if (index > av_length(arr)) {                                              \
      fcl_log("`index` exceeds arrayview length");                             \
      return ARRAYVIEW_FAIL;                                                   \
    }                                                                          \
    if (av_push_##name(arrptr, item) != ARRAYVIEW_OK)                          \
      return ARRAYVIEW_FAIL;                                                   \
                                                                               \
    memmove(&arr[index + 1], &arr[index],                                      \
            sizeof(T) * (av_length(arr) - index));                             \
    arr[index] = (T)item;                                                      \
    return ARRAYVIEW_OK;                                                       \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Return the index of the `item` if found.                                  \
   *                                                                           \
   * This function accepts a comparator callback, it can be set to `NULL` for  \
   * plain value comparison.                                                   \
   *                                                                           \
   * Returns `ARRAYVIEW_SIZEFAIL` in case of failure or item not found.        \
   */                                                                          \
  static size_t av_contains_##name(T array[], const T item,                    \
                                   int (*cmp)(const T a, const T b)) {         \
    fcl_nullguard(array, "NULL pointer", ARRAYVIEW_SIZEFAIL);                  \
                                                                               \
    size_t length = av_length(array);                                          \
    for (size_t i = 0; i < length; i++) {                                      \
      int found = (cmp == NULL) ? memcmp(&array[i], &item, sizeof(T)) == 0     \
                                : cmp(array[i], item) == 0;                    \
      if (found) {                                                             \
        return i;                                                              \
      }                                                                        \
    }                                                                          \
    return ARRAYVIEW_SIZEFAIL;                                                 \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Remove and returns the item at the specified `index`.                     \
   *                                                                           \
   * Returns `ARRAYVIEW_TYPEFAIL(T)` if no item was found or in                \
   * case an error was encountered.                                            \
   */                                                                          \
  static inline T av_rmat_##name(T array[], size_t index, int *code) {         \
    if (array == NULL || code == NULL) {                                       \
      fcl_log("NULL pointer");                                                 \
      return ARRAYVIEW_TYPEFAIL(T);                                            \
    }                                                                          \
                                                                               \
    if (index >= av_length(array)) {                                           \
      fcl_log("`index` exceeds array length");                                 \
      *code = ARRAYVIEW_FAIL;                                                  \
      return ARRAYVIEW_TYPEFAIL(T);                                            \
    }                                                                          \
                                                                               \
    T removed = array[index];                                                  \
    memmove(&array[index], &array[index + 1],                                  \
            sizeof(T) * (av_length(array) - index));                           \
    memset(array + av_length(array) - 1, 0, sizeof(T));                        \
    __avI_gethead(array)->length--;                                            \
                                                                               \
    *code = ARRAYVIEW_OK;                                                      \
    return removed;                                                            \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Remove and returns the first instance of the specified `item` in the      \
   * arrayview.                                                                \
   *                                                                           \
   * This function accepts a comparator callback, it can be set to `NULL` for  \
   * plain value comparison.                                                   \
   *                                                                           \
   * Returns `ARRAYVIEW_TYPEFAIL(T)` if no item was                            \
   * found or in case an error was encountered.                                \
   */                                                                          \
  static T av_rm_##name(T array[], const T item,                               \
                        int (*cmp)(const T a, const T b), int *code) {         \
    if (array == NULL || code == NULL) {                                       \
      fcl_log("NULL pointer");                                                 \
      return ARRAYVIEW_TYPEFAIL(T);                                            \
    }                                                                          \
                                                                               \
    size_t index = av_contains_##name(array, item, cmp);                       \
    if (index == ARRAYVIEW_SIZEFAIL) {                                         \
      *code = ARRAYVIEW_FAIL;                                                  \
      return ARRAYVIEW_TYPEFAIL(T);                                            \
    }                                                                          \
                                                                               \
    *code = ARRAYVIEW_OK;                                                      \
    return av_rmat_##name(array, index, code);                                 \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Remove all instances of the specified `item` in the arrayview.            \
   *                                                                           \
   * This function accepts a comparator callback, it can be set to `NULL` for  \
   * plain value comparison.                                                   \
   *                                                                           \
   * Returns the number of removed items.                                      \
   */                                                                          \
  static int av_rmall_##name(T array[], const T item,                          \
                             int (*cmp)(const T a, const T b)) {               \
    fcl_nullguard(array, "NULL pointer", ARRAYVIEW_FAIL);                      \
                                                                               \
    size_t removed = 0, i = 0;                                                 \
    while (i < av_length(array)) {                                             \
      int found = (cmp == NULL) ? memcmp(&array[i], &item, sizeof(T)) == 0     \
                                : cmp(array[i], item) == 0;                    \
      if (found) {                                                             \
        size_t n_found = 1;                                                    \
        for (size_t j = i; j + 1 < av_length(array); j++) {                    \
          int found_adjacent = (cmp == NULL) ? memcmp(&array[i + n_found],     \
                                                      &item, sizeof(T)) == 0   \
                                             : cmp(array[i + 1], item) == 0;   \
          if (found_adjacent)                                                  \
            n_found++;                                                         \
          else                                                                 \
            break;                                                             \
        }                                                                      \
                                                                               \
        size_t remaining = (av_length(array) - i - n_found);                   \
        memmove(&array[i], &array[i + n_found], sizeof(T) * remaining);        \
        __avI_gethead(array)->length -= n_found;                               \
        removed += n_found;                                                    \
      } else                                                                   \
        i++;                                                                   \
    }                                                                          \
    avH_set(array, 0, av_length(array), av_length(array) + removed,            \
            sizeof(T));                                                        \
    return removed;                                                            \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Remove and returns last item in the arrayview.                            \
   *                                                                           \
   * Returns `ARRAYVIEW_TYPEFAIL(T)` in case of error.                         \
   */                                                                          \
  static inline T av_pop_##name(T array[], int *code) {                        \
    if (array == NULL || code == NULL) {                                       \
      fcl_log("NULL pointer");                                                 \
      return ARRAYVIEW_TYPEFAIL(T);                                            \
    }                                                                          \
    if (av_length(array) == 0) {                                               \
      fcl_log("array is empty");                                               \
      *code = ARRAYVIEW_FAIL;                                                  \
      return ARRAYVIEW_TYPEFAIL(T);                                            \
    }                                                                          \
                                                                               \
    *code = ARRAYVIEW_OK;                                                      \
    return av_rmat_##name(array, av_length(array) - 1, code);                  \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Print the contents of an arrayview, followed by a newline separator.      \
   *                                                                           \
   * Callback `int to_string(char* buf, size_t size, const T item)` should     \
   * write the string representation of a single item (max size                \
   * `ARRAYVIEW_PRINTBUF`) to the buffer `buf`.                                \
   *                                                                           \
   * Returns generic error codes `ARRAYVIEW_OK` / `ARRAYVIEW_FAIL`.            \
   */                                                                          \
  static int av_print_##name(                                                  \
      T array[], int (*to_string)(char *buf, size_t size, const T item)) {     \
    fcl_nullguard(array, "NULL pointer", ARRAYVIEW_FAIL);                      \
                                                                               \
    av_head *head = __avI_gethead(array);                                      \
    char buffer[ARRAYVIEW_PRINTBUF] = "\0";                                    \
    printf("{ ");                                                              \
    for (size_t i = 0; i < head->length; i++) {                                \
      int printed =                                                            \
          (to_string == NULL)                                                  \
              ? snprintf(buffer, ARRAYVIEW_PRINTBUF, "%s: %p", #T, &array[i])  \
              : to_string(buffer, ARRAYVIEW_PRINTBUF, array[i]);               \
      if (printed < 0) {                                                       \
        fcl_log("string conversion failed");                                   \
        return ARRAYVIEW_FAIL;                                                 \
      }                                                                        \
      if (printed >= ARRAYVIEW_PRINTBUF) {                                     \
        fcl_log(                                                               \
            "output truncated, maximum size allowed `ARRAYVIEW_PRINTBUF`");    \
        return ARRAYVIEW_FAIL;                                                 \
      }                                                                        \
                                                                               \
      if (i == head->length - 1) {                                             \
        printf("%s }\n", buffer);                                              \
      } else {                                                                 \
        printf("%s, ", buffer);                                                \
      }                                                                        \
    }                                                                          \
                                                                               \
    return ARRAYVIEW_OK;                                                       \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Clear every item in the arrayview.                                        \
   *                                                                           \
   * Returns generic error codes `ARRAYVIEW_OK` / `ARRAYVIEW_FAIL`.            \
   */                                                                          \
  static inline int av_clear_##name(T array[]) {                               \
    fcl_nullguard(array, "NULL pointer", ARRAYVIEW_FAIL);                      \
    avH_set(array, 0, 0, av_length(array), sizeof(T));                         \
    __avI_gethead(array)->length = 0;                                          \
    return ARRAYVIEW_OK;                                                       \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Return a shallow copy of `array` or `NULL` in case of failure.            \
   */                                                                          \
  static T *av_copy_##name(T array[]) {                                        \
    fcl_nullguard(array, "NULL pointer", NULL);                                \
                                                                               \
    T *copy = av_new_##name(av_capacity(array));                               \
    if (!copy) {                                                               \
      return NULL;                                                             \
    }                                                                          \
    __avI_gethead(copy)->length = __avI_gethead(array)->length;                \
    for (size_t i = 0; i < av_length(array); i++)                              \
      copy[i] = array[i];                                                      \
                                                                               \
    return copy;                                                               \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Swap two items in the `array`.                                            \
   *                                                                           \
   * Returns generic error codes `ARRAYVIEW_OK` / `ARRAYVIEW_FAIL`.            \
   */                                                                          \
  static int av_swap_##name(T array[], size_t a, size_t b) {                   \
    fcl_nullguard(array, "NULL pointer", ARRAYVIEW_FAIL);                      \
                                                                               \
    if (a >= av_length(array)) {                                               \
      fcl_log("index `a` out of bounds");                                      \
      return ARRAYVIEW_FAIL;                                                   \
    }                                                                          \
    if (b >= av_length(array)) {                                               \
      fcl_log("index `b` out of bounds");                                      \
      return ARRAYVIEW_FAIL;                                                   \
    }                                                                          \
                                                                               \
    T tmp = array[a];                                                          \
    array[a] = array[b];                                                       \
    array[b] = tmp;                                                            \
                                                                               \
    return ARRAYVIEW_OK;                                                       \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Create a new arrayview from a slice of `arr`.                             \
   *                                                                           \
   * `arr` can be another arrayview or a native array.                         \
   *                                                                           \
   * Returns `NULL` in case of failure.                                        \
   */                                                                          \
  static T* av_slice_##name(const T arr[], int start, int end) {               \
    fcl_nullguard(arr, "NULL pointer", NULL);                                  \
                                                                               \
    T* res = av_empty_##name();                                                \
    for (int i = start; i < end; i++) {                                        \
      av_push_##name(&res, arr[i]);                                            \
    }                                                                          \
    return res;                                                                \
  }                                                                            

#endif // FCL_ARRAYVIEW_IMPL

#endif // FCL_ARRAYVIEW_H
