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
static inline opt_##T opt_of(T* t) { \
  return (opt_##T){ .get = t, .is_null = (t == NULL) ? true : false }; \
}

#endif
