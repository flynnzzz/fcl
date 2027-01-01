/*
 * strtype.h
 */

#ifndef FCL_STRTYPE_H
#define FCL_STRTYPE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STR_OK (1)
#define STR_FAIL (0)
#define STR_MAXSIZE SIZE_MAX

#define fcl_log(message)                                                       \
  (fprintf(stderr, "line %d, %s: %s\n", __LINE__, __func__, message))

/*
 * Return `errcode` after logging `message` if `pointer` is `NULL`.
 */
#define fcl_nullguard(pointer, message, errcode)                               \
  do {                                                                         \
    if (pointer == NULL) {                                                     \
      fcl_log(message);                                                        \
      return errcode;                                                          \
    }                                                                          \
  } while (0)

/*
 * Resolve the allocator to use: falls back to the default `malloc` based
 * allocator when `alctr` is `NULL`.
 */
#define __alctr_or_default(alctr) ((alctr == NULL) ? &strH_default_allocator : alctr)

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
 * Contex clearing function.
 */
  int (*clear)(const struct fcl_alctr* self);
} Allocator;

#endif // FCL_ALLOCATOR

/*
 * Default `alloc` implementation backed by `malloc`.
 *
 * `self` is ignored, `size` bytes are requested from the heap.
 * Returns the allocated block or `NULL` on failure.
 */
static inline void* strH_default_alloc(
    const Allocator* self,
    size_t size) {
  /* [[ unused ]] */
  (void)self;
  return malloc(size);
}

/*
 * Default `free` implementation backed by `free`.
 *
 * `self` is ignored.
 * Returns generic error codes `STR_OK` / `STR_FAIL`.
 */
static inline int strH_default_free(
    const Allocator* self,
    void* ptr) {
  /* [[ unused ]] */
  (void)self;
  fcl_nullguard(ptr, "NULL pointer", STR_FAIL);
  free(ptr);
  return STR_OK;
}

/*
 * Default `clear` implementation, a no-op.
 *
 * `self` is ignored.
 * Returns `STR_FAIL` since there is no context to clear.
 */
static inline int strH_default_clear(const Allocator* self) {
  /* [[ unused ]] */
  (void)self;
  fcl_log("No-op");
  return STR_FAIL;
}

/*
 * The default `Allocator` instance, backed by `malloc` / `free`.
 * Used whenever a `NULL` allocator is passed in.
 */
static Allocator strH_default_allocator = {
  .context = NULL,
  .alloc = strH_default_alloc,
  .free = strH_default_free,
  .clear = strH_default_clear,
};

typedef struct fcl_str {
  char *cstring;
  size_t length;
  const Allocator *allocator;
} String;

static String* __strI_empty(const Allocator* allocator, size_t length) {
  const Allocator* alctr = __alctr_or_default(allocator);

  String *str = (String *)alctr->alloc(alctr, sizeof(String));
  fcl_nullguard(str, "allocation failed", NULL);
  str->allocator = alctr;
  str->length = length;

  int real_len = str->length + 1;
  str->cstring = (char *)alctr->alloc(alctr, real_len);
  fcl_nullguard(str->cstring, "allocation failed", NULL);

  return str;
}

static inline String *str_new(
    const Allocator *allocator,
    const char* res_str) {
  fcl_nullguard(res_str, "NULL pointer", NULL);
  String *str = __strI_empty(allocator, strlen(res_str));
  memcpy(str->cstring, res_str, str->length + 1);
  fcl_nullguard(res_str, "memory copy failed", NULL);
  str->cstring[str->length] = '\0';

  return str;
}

static inline String *str_cp(
    const Allocator* allocator,
    const String* str) {
  fcl_nullguard(str, "NULL pointer", NULL);
  String* cpy = __strI_empty(allocator, str->length);
  memcpy(cpy->cstring, str->cstring, str->length + 1);
  fcl_nullguard(cpy->cstring, "memory copy failed", NULL);
  cpy->cstring[cpy->length] = '\0';

  return cpy;
}

static inline String *str_cat(
    const Allocator* allocator,
    const String* dest,
    const String* src) {
  if (STR_MAXSIZE - dest->length - 1 <= src->length) {
    fcl_log("Max size exceeded");
    return NULL;
  }

  size_t tot_len = dest->length + src->length;
  String* res = __strI_empty(allocator, tot_len);
  fcl_nullguard(res, "allocation failed", NULL);

  memcpy(res->cstring, dest->cstring, dest->length);
  memcpy(res->cstring + dest->length, src->cstring, src->length);
  res->cstring[res->length] = '\0';

  return res;
}

static inline String *str_ccat(
    const Allocator* allocator,
    const String* dest,
    const char* src) {
  size_t src_length = strlen(src);
  if (STR_MAXSIZE - dest->length - 1 <= src_length) {
    fcl_log("Max size exceeded");
    return NULL;
  }
  size_t tot_len = dest->length + src_length;

  String* res = __strI_empty(allocator, tot_len);
  fcl_nullguard(res, "allocation failed", NULL);

  memcpy(res->cstring, dest->cstring, dest->length);
  memcpy(res->cstring + dest->length, src, src_length);
  res->cstring[res->length] = '\0';

  return res;
}

static inline int str_free(String *str) {
  const Allocator* alctr = str->allocator;

  int err;
  err = alctr->free(alctr, str->cstring); 
  err = alctr->free(alctr, str); 

  return err;
}

static inline int str_println(const String* str) { return puts(str->cstring); }

static String* str_replace(
    const Allocator* allocator,
    const String* src,
    const char* old_str,
    const char* new_str) {
  size_t old_len = strlen(old_str), new_len = strlen(new_str);
  if (!src->length | !old_len | !new_len) {
    return str_cp(src->allocator, src);
  }

  char *matches[1000];
  size_t occurences = 0; 

  char *match;
  char *haysack = src->cstring;
  while ((match = strstr(haysack, old_str)) != NULL) {
    matches[occurences] = match;
    size_t skip = (size_t)(match - haysack);
    haysack += skip + old_len;
    occurences++;
  }

  if (occurences == 0)
    return str_cp(src->allocator, src);

  size_t final_size =
      src->length + (new_len - old_len) * occurences;

  String* res = __strI_empty(allocator, final_size);
  fcl_nullguard(res, "allocation failed", NULL);

  char *src_str = src->cstring;
  char *res_str = res->cstring;

  for (size_t i = 0; i < occurences; i++) {
    match = matches[i];

    size_t dist = (size_t)(match - src_str);
    memcpy(res_str, src_str, dist);
    res_str += dist;
    memcpy(res_str, new_str, new_len);
    res_str += new_len;
    src_str = match + old_len;
  }

  char* remaining = match + old_len;
  memcpy(res_str, remaining, strlen(remaining));
  res_str[final_size] = '\0';

  return res;
}

#endif // FCL_STRTYPE_H
