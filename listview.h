/*
 * listview.h
 *
 * Circular, non-owning doubly linked list interface.
 *
 * This implementation makes use of the `hidden header` method by
 * storing metadata in a memory block right before the the first node.
 *
 * The first node (otherwise referred to as the `head`) acts as a sentinel 
 * node to signal the start (or end) of the list.
 * Almost every function from this library requires passing in that first node
 * as argument.
 *
 * The API Achieves generics like behaviour through the use of token pasting by
 * macros, it exchanges code length for simplicity and compile time type
 * checking. A `LISTVIEW_DEFINE(name, T)` block generates the `Node_##name`
 * type along with typed versions of every function in the module.
 *
 * `listview`s are *non-owning*, it is responsibility of the
 * caller to free eventual allocated items.
 *
 * **On error codes**:
 *
 * In functions which do not have a useful return value, a generic error
 * code of integer type will be returned instead.
 * On the other hand, if they do have a return value, and it is of generic `T`
 * type, a zero-initiated value of that type is returned.
 *
 * Generic failure indicators:
 * - LV_FAIL (0)
 * - LV_OK (1)
 *
 * If a function is instead expected to return a `size_t` type, a
 * failure can be identified by comparing the return value with the largest
 * possible representable number by that type:
 *
 * `size_t` failure indicator:
 * - LV_SIZEFAIL
 */

#ifndef FCL_LISTVIEW_H
#define FCL_LISTVIEW_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define LV_OK 1
#define LV_FAIL 0
#define LV_SIZEFAIL SIZE_MAX
#define LV_PRINTBUF 256
#define LV_DEFAULT_CONTENT(T) ((T){0})

#ifdef FCL_LISTVIEW_IMPL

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
#define __alctr_or_default(alctr) ((alctr == NULL) ? &lvH_default_allocator : alctr)

/*
 * Iterate `node` forward through every item in the list, starting
 * from the first item and stopping at the `head` sentinel.
 */
#define lv_foreach(node, head)                                                 \
  for ((node) = (head)->next; (node) != (head); (node) = (node)->next)

/*
 * Iterate `node` backwards through every item in the list, starting
 * from the last item and stopping at the `head` sentinel.
 */
#define lv_foreach_reverse(node, head)                                         \
  for ((node) = (head)->prev; (node) != (head); (node) = (node)->prev)

/*
 * Iterate `i` from `0` to one before the length of the list.
 */
#define lv_iforeach(i, head)                                                   \
  for ((i) = 0; (i) < lv_length(head); (i)++)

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

#endif

/*
 * Default `alloc` implementation backed by `malloc`.
 *
 * `self` is ignored, `size` bytes are requested from the heap.
 * Returns the allocated block or `NULL` on failure.
 */
static inline void* lvH_default_alloc(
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
 * Returns generic error codes `LV_OK` / `LV_FAIL`.
 */
static inline int lvH_default_free(
    const Allocator* self,
    void* ptr) {
  /* [[ unused ]] */
  (void)self;
  fcl_nullguard(ptr, "NULL pointer", LV_FAIL);
  free(ptr);
  return LV_OK;
}

/*
 * Default `clear` implementation, a no-op.
 *
 * `self` is ignored.
 * Returns `LV_FAIL` since there is no context to clear.
 */
static inline int lvH_default_clear(const Allocator* self) {
  /* [[ unused ]] */
  (void)self;
  fcl_log("No-op");
  return LV_FAIL;
}

/*
 * The default `Allocator` instance, backed by `malloc` / `free`.
 * Used whenever a `NULL` allocator is passed in.
 */
static Allocator lvH_default_allocator = {
  .context = NULL,
  .alloc = lvH_default_alloc,
  .free = lvH_default_free,
  .clear = lvH_default_clear,
};

/*
 * Hidden header layout, in memory order:
 *
 *   [ size_t length ][ const Allocator* alctr ][ Node sentinel ... ]
 *
 * `__lvI_alctr_ptr` points to the allocator slot, stored immediately
 * before the `head` node in memory.
 */
static inline const Allocator**
__lvI_alctr_ptr(const void* head) { return (const Allocator **)head - 1; }

/*
 * Pointer to the list length slot, stored immediately before the
 * allocator slot.
 */
static inline size_t*
__lvI_size_ptr(const void* head) { return (size_t *)__lvI_alctr_ptr(head) - 1; }

/*
 * Returns the allocator stored in the hidden header.
 */
static inline const Allocator*
__lvI_alctr(const void* head) { return *__lvI_alctr_ptr(head); }


/*
 * Returns the length of a linked list.
 *
 * Returns `LV_SIZEFAIL` in case of failure.
 */
static inline size_t lv_length(const void* head) {
  fcl_nullguard(head, "NULL pointer", LV_SIZEFAIL);
  return *__lvI_size_ptr(head);
}

#define LISTVIEW_DEFINE(name, T)                                               \
                                                                               \
  /*                                                                           \
   * Single list item node holding one item of type `T`.                       \
   *                                                                           \
   * `next` and `prev` point to the neighbouring nodes, forming the            \
   * circular doubly linked chain.                                             \
   */                                                                          \
  typedef struct fcl_node_##name {                                             \
    const T contents;                                                          \
    struct fcl_node_##name *next, *prev;                                       \
  } Node_##name;                                                               \
                                                                               \
  /*                                                                           \
   * Allocate an empty linked list.                                            \
   *                                                                           \
   * The allocator is stored in the hidden header and used by every later      \
   * call that allocates or frees nodes. Heap allocation with `malloc` is      \
   * the default choice if `alctr` is `NULL`.                                  \
   *                                                                           \
   * Returns `NULL` on failure.                                                \
   */                                                                          \
  static Node_##name* lv_empty_##name(const Allocator* alctr) {                \
    const Allocator* a = __alctr_or_default(alctr);                            \
    size_t* size = (size_t *)a->alloc(                                         \
        a, sizeof(size_t) + sizeof(const Allocator*) + sizeof(Node_##name));   \
    fcl_nullguard(size, "NULL pointer", NULL);                                 \
                                                                               \
    *size = 0;                                                                 \
                                                                               \
    const Allocator** alctr_ptr = (const Allocator **)(size + 1);              \
    *alctr_ptr = a;                                                            \
                                                                               \
    Node_##name* self = (Node_##name *)(alctr_ptr + 1);                        \
    Node_##name temp = (Node_##name) {                                         \
      .contents = LV_DEFAULT_CONTENT(T),                                       \
      .next = self,                                                            \
      .prev = self,                                                            \
    };                                                                         \
    memcpy(self, &temp, sizeof(Node_##name));                                  \
    return self;                                                               \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Append a new node holding `contents` to the back of the list.             \
   *                                                                           \
   * The new node is linked between the previous last node and the             \
   * `head` sentinel, preserving the circular structure. Memory is             \
   * allocated with the allocator stored in the list.                          \
   *                                                                           \
   * Returns a pointer to the newly appended node or `NULL` on failure.        \
   */                                                                          \
  static Node_##name* lv_append_##name(                                        \
      Node_##name* head, const T contents) {                                   \
    fcl_nullguard(head, "NULL pointer", NULL);                                 \
                                                                               \
    const Allocator* a = __lvI_alctr(head);                                    \
    Node_##name* new_ptr =                                                     \
        (Node_##name *)a->alloc(a, sizeof(Node_##name));                       \
    fcl_nullguard(new_ptr, "allocation failed", NULL);                         \
                                                                               \
    Node_##name new_node = (Node_##name){ .contents = contents };              \
    memcpy(new_ptr, &new_node, sizeof(Node_##name));                           \
                                                                               \
    new_ptr->next = head;                                                      \
                                                                               \
    Node_##name* last_node = head->prev;                                       \
    last_node->next = new_ptr;                                                 \
    new_ptr->prev = last_node;                                                 \
                                                                               \
    head->prev = new_ptr;                                                      \
                                                                               \
    size_t* size = __lvI_size_ptr(head);                                       \
    (*size)++;                                                                 \
                                                                               \
    return new_ptr;                                                            \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Returns the last item of a linked list.                                   \
   *                                                                           \
   * Returns `LV_DEFAULT_CONTENT(T)` in case of failure.                       \
   */                                                                          \
  static inline T lv_getl_##name(const Node_##name* head) {                    \
    fcl_nullguard(head, "NULL pointer", LV_DEFAULT_CONTENT(T));                \
    return head->prev->contents;                                               \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Returns the first item of a linked list.                                  \
   *                                                                           \
   * Returns `LV_DEFAULT_CONTENT(T)` in case of failure.                       \
   */                                                                          \
  static inline T lv_getf_##name(const Node_##name* head) {                    \
    fcl_nullguard(head, "NULL pointer", LV_DEFAULT_CONTENT(T));                \
    return head->next->contents;                                               \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Returns the node at `index`, counting from the first item.                \
   *                                                                           \
   * Walks from the nearer end of the circular chain (`next` for indices       \
   * in the first half, `prev` for the rest) to minimize traversal steps.      \
   *                                                                           \
   * Returns `NULL` in case of failure.                                        \
   */                                                                          \
  static Node_##name* lvH_step_to_##name(                                      \
      const Node_##name* head, size_t index) {                                 \
    fcl_nullguard(head, "NULL pointer", NULL);                                 \
    size_t len = lv_length(head);                                              \
                                                                               \
    Node_##name* current = (Node_##name*)head;                                 \
    if (index < len / 2) {                                                     \
      current = current->next;                                                 \
      for (size_t i = 0; i < index; i++) {                                     \
        current = current->next;                                               \
      }                                                                        \
    } else {                                                                   \
      current = current->prev;                                                 \
      for (size_t i = 1; i < len - index; i++) {                               \
        current = current->prev;                                               \
      }                                                                        \
    }                                                                          \
    return current;                                                            \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Returns the item at `index`, counting from the first item.                \
   *                                                                           \
   * Returns `LV_DEFAULT_CONTENT(T)` if `index` is out of bounds, no node      \
   * was found at that index, or any other error was encountered.              \
   */                                                                          \
  static inline T lv_get_##name(const Node_##name* head, size_t index) {       \
    fcl_nullguard(head, "NULL pointer", LV_DEFAULT_CONTENT(T));                \
    size_t len = lv_length(head);                                              \
    if (index >= len) {                                                        \
      fcl_log("index exceeds list length");                                    \
      return LV_DEFAULT_CONTENT(T);                                            \
    }                                                                          \
    Node_##name* found = lvH_step_to_##name(head, index);                      \
    fcl_nullguard(                                                             \
        found,                                                                 \
        "node could not be found at specified index",                          \
        LV_DEFAULT_CONTENT(T)                                                  \
    );                                                                         \
                                                                               \
    return found->contents;                                                    \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Insert a new node holding `contents` at position `index`,                 \
   * automatically linking it between the existing neighbouring nodes.         \
   *                                                                           \
   * `index == len` appends to the back of the list, `index > len` is          \
   * rejected as out of bounds. Memory is allocated with the allocator         \
   * stored in the list.                                                       \
   *                                                                           \
   * Returns generic error codes `LV_OK` / `LV_FAIL`.                          \
   */                                                                          \
  static int lv_insert_##name(                                                 \
      Node_##name* head,                                                       \
      size_t index,                                                            \
      const T contents) {                                                      \
    fcl_nullguard(head, "NULL pointer", LV_FAIL);                              \
    const Allocator* a = __lvI_alctr(head);                                    \
    size_t len = lv_length(head);                                              \
    if (index > len) {                                                         \
      fcl_log("index exceeds list length");                                    \
      return LV_FAIL;                                                          \
    }                                                                          \
    if (index == len) {                                                        \
      lv_append_##name(head, contents);                                        \
      return LV_OK;                                                            \
    }                                                                          \
                                                                               \
    Node_##name* insert_ptr =                                                  \
        (Node_##name *)a->alloc(a, sizeof(Node_##name));                       \
    fcl_nullguard(insert_ptr, "allocation failed", LV_FAIL);                   \
    Node_##name temp = (Node_##name){ .contents = contents };                  \
    memcpy(insert_ptr, &temp, sizeof(Node_##name));                            \
                                                                               \
    Node_##name* found = lvH_step_to_##name(head, index);                      \
    fcl_nullguard(                                                             \
        found,                                                                 \
        "node could not be found at specified index",                          \
        LV_FAIL                                                                \
    );                                                                         \
                                                                               \
    insert_ptr->next = found;                                                  \
    insert_ptr->prev = found->prev;                                            \
    found->prev->next = insert_ptr;                                            \
    found->prev = insert_ptr;                                                  \
                                                                               \
    size_t* size = __lvI_size_ptr(head);                                       \
    (*size)++;                                                                 \
                                                                               \
    return LV_OK;                                                              \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Remove the node at `index`, freeing it, and returns its contents.         \
   *                                                                           \
   * The node is freed with the allocator stored in the list.                  \
   *                                                                           \
   * Returns `LV_DEFAULT_CONTENT(T)` if `index` is out of bounds, no node      \
   * was found at that index, or any other error was encountered.              \
   */                                                                          \
  static inline T lv_rm_##name(Node_##name* head, size_t index) {              \
    fcl_nullguard(head, "NULL pointer", LV_DEFAULT_CONTENT(T));                \
    if (index >= lv_length(head)) {                                            \
      fcl_log("index exceeds list length");                                    \
      return LV_DEFAULT_CONTENT(T);                                            \
    }                                                                          \
                                                                               \
    Node_##name* found = lvH_step_to_##name(head, index);                      \
    fcl_nullguard(                                                             \
        found,                                                                 \
        "node could not be found at specified index",                          \
        LV_DEFAULT_CONTENT(T)                                                  \
    );                                                                         \
                                                                               \
    T contents = found->contents;                                              \
                                                                               \
    found->prev->next = found->next;                                           \
    found->next->prev = found->prev;                                           \
                                                                               \
    size_t* size = __lvI_size_ptr(head);                                       \
    (*size)--;                                                                 \
                                                                               \
    const Allocator* a = __lvI_alctr(head);                                    \
    a->free(a, found);                                                         \
                                                                               \
    return contents;                                                           \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Free memory occupied by a linked list.                                    \
   *                                                                           \
   * Frees every item node as well as the hidden header block holding          \
   * the `head` sentinel. Memory is released with the allocator stored in      \
   * the list.                                                                 \
   *                                                                           \
   * NOTE: `listview`s are *non-owning*, it is responsibility of the           \
   * caller to free eventual allocated items.                                  \
   *                                                                           \
   * Returns generic error codes `LV_OK` / `LV_FAIL`.                          \
   */                                                                          \
  static int lv_free_##name(Node_##name* head) {                               \
    fcl_nullguard(head, "NULL pointer", LV_FAIL);                              \
    const Allocator* a = __lvI_alctr(head);                                    \
    size_t len = lv_length(head);                                              \
                                                                               \
    Node_##name* curr = head->next;                                            \
    for (size_t i = 0; i < len; i++) {                                         \
      Node_##name* next = curr->next;                                          \
      a->free(a, curr);                                                        \
      curr = next;                                                             \
    }                                                                          \
                                                                               \
    a->free(a, __lvI_size_ptr(head));                                          \
    return LV_OK;                                                              \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Create a linked list from an array of `len` items.                        \
   *                                                                           \
   * Items are appended in order, so the resulting first item matches          \
   * `array[0]` and the last matches `array[len - 1]`.                         \
   *                                                                           \
   * Heap allocation with `malloc` is the default choice if                    \
   * `alctr` is `NULL`.                                                        \
   *                                                                           \
   * Returns `NULL` on failure.                                                \
   */                                                                          \
  static Node_##name* lv_from_array_##name(                                    \
      const Allocator* alctr,                                                  \
      const T array[],                                                         \
      size_t len) {                                                            \
    fcl_nullguard(array, "NULL pointer", NULL);                                \
                                                                               \
    const Allocator* a = __alctr_or_default(alctr);                            \
    Node_##name* n = lv_empty_##name(a);                                       \
                                                                               \
    fcl_nullguard(n, "allocation failed", NULL);                               \
                                                                               \
    for (size_t i = 0; i < len; i++) {                                         \
      lv_append_##name(n, array[i]);                                           \
    }                                                                          \
                                                                               \
    return n;                                                                  \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Create an array from a linked list, copying every item in                 \
   * forward order.                                                            \
   *                                                                           \
   * Heap allocation with `malloc` is the default choice if                    \
   * `alctr` is `NULL`.                                                        \
   *                                                                           \
   * Returns `NULL` on failure.                                                \
   */                                                                          \
  static T* lv_to_array_##name(                                                \
      const Allocator* alctr,                                                  \
      const Node_##name* head) {                                               \
    fcl_nullguard(head, "NULL pointer", NULL);                                 \
                                                                               \
    size_t len = lv_length(head);                                              \
    if (len == 0)                                                              \
        return NULL;                                                           \
    const Allocator* a = __alctr_or_default(alctr);                            \
                                                                               \
    T* n = (T *)a->alloc(a, sizeof(T) * len);                                  \
    fcl_nullguard(n, "allocation failed", NULL);                               \
                                                                               \
    size_t i = 0;                                                              \
    Node_##name* node;                                                         \
    lv_foreach(node, head) {                                                   \
      n[i] = node->contents;                                                   \
      i++;                                                                     \
    }                                                                          \
                                                                               \
    return n;                                                                  \
  }                                                                            \
                                                                               \
  /*                                                                           \
   * Print the contents of a linked list, followed by a newline separator.     \
   *                                                                           \
   * Items are printed in forward order, wrapped in curly braces and           \
   * separated by commas.                                                      \
   *                                                                           \
   * Callback `int to_string(char* buf, size_t size, const T item)` should     \
   * write the string representation of a single item (max size                \
   * `LV_PRINTBUF`) to the buffer `buf`.                                       \
   * Passing `NULL` instead prints each node's address via `%p`.               \
   *                                                                           \
   * Returns generic error codes `LV_OK` / `LV_FAIL`.                          \
   */                                                                          \
  static int lv_print_##name(                                                  \
      const Node_##name* head,                                                 \
      int (*to_str)(char* buf, size_t size, const T item)) {                   \
    fcl_nullguard(head, "NULL pointer", LV_FAIL);                              \
                                                                               \
    char buffer[LV_PRINTBUF] = "\0";                                           \
    printf("{ ");                                                              \
                                                                               \
    Node_##name* node, *last = head->prev;                                     \
    lv_foreach(node, head) {                                                   \
                                                                               \
      int printed = (to_str == NULL) ?                                         \
        snprintf(buffer, LV_PRINTBUF, "%p", node) :                            \
        to_str(buffer, LV_PRINTBUF, node->contents);                           \
                                                                               \
        if (printed < 0) {                                                     \
          fcl_log("string conversion failed");                                 \
          return LV_FAIL;                                                      \
        }                                                                      \
        if (printed >= LV_PRINTBUF) {                                          \
          fcl_log("output truncated, maximum size allowed `LV_PRINTBUF`");     \
          return LV_FAIL;                                                      \
        }                                                                      \
                                                                               \
      if (node == last) {                                                      \
        printf("%s }\n", buffer);                                              \
      } else {                                                                 \
        printf("%s, ", buffer);                                                \
      }                                                                        \
    }                                                                          \
                                                                               \
    return LV_OK;                                                              \
  }                                                                            \

#endif // FCL_LISTVIEW_IMPL

#endif // FCL_LISTVIEW_H
