/*
 * optional.h
 *
 * Optional-type wrapper via macro. Provides empty and value-wrapping helpers for any type T.
 *
 * Usage pattern: `OPTIONAL_DEFINE(T)` generates `opt_T` type with `opt_of_T()` constructor
 * and `opt_empty_T()` null-variant. The struct holds a pointer to the value and an `is_null` flag.
 *
 * This module is lightweight and intended for simple optional semantics without heap allocation.
 *
 * **On error codes**:
 *
 * - Constructors return fully initialized structs (no errors possible since no allocation).
 * - Access functions check `.is_null` before dereferencing pointer in `.get`.
 */

#ifndef FCL_OPTIONAL_H
#define FCL_OPTIONAL_H

#include <stddef.h>
#include <stdbool.h>

#define OPTIONAL_DEFINE(T) \
typedef struct fcl_opt_##T { \
  T* get; \
  bool is_null; \
} opt_##T; \
 \
static inline opt_##T opt_of_##T(T* t) { \
  return (opt_##T){ .get = t, .is_null = (t == NULL) ? true : false }; \
} \
static inline opt_##T opt_empty_##T() { \
  return (opt_##T){ .get = NULL, .is_null = true }; \
}

#endif
