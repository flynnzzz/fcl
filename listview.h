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
 * `listview`s are *non-owning*, it is responsability of the
 * caller to free eventual allocated items.
 *
 * NOTE: not yet implemented
 * The API Achieves generics like behaviour through the use of token pasting by
 * macros, it exchanges code length for simplicity and compile time type
 * checking.
 *
 * **On error codes**:
 *
 * In functions which do not have a useful return value, a generic error
 * code of integer type will be returned instead.
 * On the other hand, if they do have a return value, and it is of generic `T`
 * type, a zero-initiated value of that type is returned.
 * TODO: implement
 * In such cases, an out parameter signaling error status is required.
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

#ifndef FCL_LINKED_LIST_H
#define FCL_LINKED_LIST_H
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>

#define LV_OK 1
#define LV_FAIL 0
#define LV_DEFAULT_CONTENT ((T){0})
#define LV_PRINTBUF 256
#define LV_SIZEFAIL SIZE_MAX

typedef int T;

/*
 * Print `message` to `stderr`, prefixed with the line number and
 * name of the enclosing function.
 */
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
 * - `contex`: 
 *    Could be a block of memory or a struct pointer, 
 *    how it's utilized is completely up to the user.
 *
 * - `alloc`: 
 *    Allocator function.
 *
 * - `free`: 
 *    Freeing function.
 *
 * - `clear`: 
 *    Function that clears `contex`.
 */
typedef struct fcl_alctr {
  void* contex;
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
  .contex = NULL,
  .alloc = lvH_default_alloc,
  .free = lvH_default_free,
  .clear = lvH_default_clear,
};

/*
 * Single list item.
 *
 * Fields:
 *
 * - `contents`: 
 *    The generic item of type `T` stored in the node.
 *
 * - `next`, `prev`: 
 *    Pointers to the neighbouring nodes, forming the circular
 *    doubly linked chain.
 */
typedef struct fcl_node {
  T contents;
  struct fcl_node* next, * prev;
} Node;

/*
 * Pointer to the hidden header holding the list length, stored
 * immediately before the `head` node in memory.
 */
static inline size_t*
__lvI_size_ptr(const Node* head) { return (size_t *)head - 1; }


/*
 * Allocate an empty linked list.
 *
 * Heap allocation with `malloc` is the default choice if
 * `alctr` is `NULL`.
 *
 * Returns `NULL` on failure.
 */
static Node* lv_empty(const Allocator* alctr) {
  const Allocator* a = __alctr_or_default(alctr);
  size_t* size = (size_t *)a->alloc(a, sizeof(size_t) + sizeof(Node));
  fcl_nullguard(size, "NULL pointer", NULL);

  *size = 0;

  Node* self = (Node *)(size + 1);
  self->contents = LV_DEFAULT_CONTENT;
  self->next = self;
  self->prev = self;

  return self;
}

/*
 * Append a new node holding `contents` to the back of the list.
 *
 * The new node is linked between the previous last node and the
 * `head` sentinel, preserving the circular structure.
 *
 * Heap allocation with `malloc` is the default choice if
 * `alctr` is `NULL`.
 *
 * Returns a pointer to the newly appended node or `NULL` on failure.
 */
static Node* lv_append(
    const Allocator* alctr,
    Node* head, const T contents) {
  fcl_nullguard(head, "NULL pointer", NULL);

  const Allocator* a = __alctr_or_default(alctr);
  Node* new_node = (Node *)a->alloc(a, sizeof(Node));

  fcl_nullguard(new_node, "allocation failed", NULL);

  new_node->contents = contents;
  new_node->next = head;

  Node* last_node = head->prev;
  last_node->next = new_node;
  new_node->prev = last_node;

  head->prev = new_node;

  size_t* size = __lvI_size_ptr(head);
  (*size)++;

  return new_node;
}

/*
 * Returns the length of a linked list.
 *
 * Returns `LV_SIZEFAIL` in case of failure.
 */
static inline size_t lv_length(const Node* head) {
  fcl_nullguard(head, "NULL pointer", LV_SIZEFAIL);
  return *__lvI_size_ptr(head);
}

/*
 * Returns the last item of a linked list.
 *
 * Returns `LV_DEFAULT_CONTENT` in case of failure.
 */
static inline T lv_getl(const Node* head) {
  fcl_nullguard(head, "NULL pointer", LV_DEFAULT_CONTENT);
  return head->prev->contents;
}

/*
 * Returns the first item of a linked list.
 *
 * Returns `LV_DEFAULT_CONTENT` in case of failure.
 */
static inline T lv_getf(const Node* head) {
  fcl_nullguard(head, "NULL pointer", LV_DEFAULT_CONTENT);
  return head->next->contents;
}

/*
 * Returns the node at `index`, counting from the first item.
 *
 * Walks from the nearer end of the circular chain (`next` for indices
 * in the first half, `prev` for the rest) to minimize traversal steps.
 *
 * Returns `NULL` in case of failure.
 */
static Node* lvH_step_to(const Node* head, size_t index) {
  fcl_nullguard(head, "NULL pointer", NULL);
  size_t len = lv_length(head);

  Node* current = (Node*)head;
  if (index < len / 2) {
    current = current->next;
    for (size_t i = 0; i < index; i++) {
      current = current->next;
    }
  } else {
    current = current->prev;
    for (size_t i = 1; i < len - index; i++) {
      current = current->prev;
    }
  }
  return current;
}

/*
 * Returns the item at `index`, counting from the first item.
 *
 * Returns `LV_DEFAULT_CONTENT` if `index` is out of bounds, no node
 * was found at that index, or any other error was encountered.
 */
static inline T lv_get(const Node* head, size_t index) {
  fcl_nullguard(head, "NULL pointer", LV_DEFAULT_CONTENT);
  size_t len = lv_length(head);
  if (index >= len) {
    fcl_log("index exceeds list length");
    return LV_DEFAULT_CONTENT;
  }
  Node* found = lvH_step_to(head, index);
  fcl_nullguard(
      found,
      "node could not be found at specified index",
      LV_DEFAULT_CONTENT
  );

  return found->contents;
}

/*
 * Insert a new node holding `contents` at position `index`,
 * automatically linking it between the existing neighbouring nodes.
 *
 * `index == len` appends to the back of the list, `index > len` is
 * rejected as out of bounds.
 *
 * Heap allocation with `malloc` is the default choice if
 * `alctr` is `NULL`.
 *
 * Returns generic error codes `LV_OK` / `LV_FAIL`.
 */
static int lv_insert(
    const Allocator* alctr,
    Node* head,
    size_t index,
    const T contents) {
  fcl_nullguard(head, "NULL pointer", LV_FAIL);
  const Allocator* a = __alctr_or_default(alctr);
  size_t len = lv_length(head);
  if (index > len) {
    fcl_log("index exceeds list length");
    return LV_FAIL;
  }
  if (index == len) {
    lv_append(alctr, head, contents);
    return LV_OK;
  }

  Node* to_insert = (Node *)a->alloc(a, sizeof(Node));
  fcl_nullguard(to_insert, "allocation failed", LV_FAIL);
  to_insert->contents = contents;

  Node* found = lvH_step_to(head, index);
  fcl_nullguard(
      found,
      "node could not be found at specified index",
      LV_FAIL
  );

  to_insert->next = found;
  to_insert->prev = found->prev;
  found->prev->next = to_insert;
  found->prev = to_insert;

  size_t* size = __lvI_size_ptr(head);
  (*size)++;

  return LV_OK;
}

/*
 * Remove the node at `index` and returns its contents.
 *
 * The removed node is unlinked from the circular chain, but its
 * memory is *not* freed, freeing is left to the caller since
 * `listview`s are *non-owning*.
 *
 * Returns `LV_DEFAULT_CONTENT` if `index` is out of bounds, no node
 * was found at that index, or any other error was encountered.
 */
static inline T lv_rm(Node* head, size_t index) {
  fcl_nullguard(head, "NULL pointer", LV_DEFAULT_CONTENT);
  if (index >= lv_length(head)) {
    fcl_log("index exceeds list length");
    return LV_DEFAULT_CONTENT;
  }

  Node* found = lvH_step_to(head, index);
  fcl_nullguard(
      found,
      "node could not be found at specified index",
      LV_DEFAULT_CONTENT
  );

  found->prev->next = found->next;
  found->next->prev = found->prev;

  size_t* size = __lvI_size_ptr(head);
  (*size)--;

  return found->contents;
}

/*
 * Free memory occupied by a linked list.
 *
 * Frees every item node as well as the hidden header block holding
 * the `head` sentinel.
 *
 * NOTE: `listview`s are *non-owning*, it is responsability of the
 * caller to free eventual allocated items.
 *
 * Returns generic error codes `LV_OK` / `LV_FAIL`.
 */
static int lv_free(const Allocator* alctr, Node* head) {
  fcl_nullguard(head, "NULL pointer", LV_FAIL);
  const Allocator* a = __alctr_or_default(alctr);
  size_t len = lv_length(head);

  Node* curr = head->next;
  for (size_t i = 0; i < len; i++) {
    Node* next = curr->next;
    a->free(a, curr);
    curr = next;
  }

  a->free(a, __lvI_size_ptr(head));
  return LV_OK;
}

/*
 * Create a linked list from an array of `len` items.
 *
 * Items are appended in order, so the resulting first item matches
 * `array[0]` and the last matches `array[len - 1]`.
 *
 * Heap allocation with `malloc` is the default choice if
 * `alctr` is `NULL`.
 *
 * Returns `NULL` on failure.
 */
static Node* lv_from_array(
    const Allocator* alctr,
    const T array[],
    size_t len) {
  fcl_nullguard(array, "NULL pointer", NULL);

  const Allocator* a = __alctr_or_default(alctr);
  Node* n = lv_empty(a);

  fcl_nullguard(n, "allocation failed", NULL);

  for (size_t i = 0; i < len; i++) {
    lv_append(a, n, array[i]);
  }

  return n;
}

/*
 * Create an array from a linked list, copying every item in
 * forward order.
 *
 * Heap allocation with `malloc` is the default choice if
 * `alctr` is `NULL`.
 *
 * Returns `NULL` on failure.
 */
static T* lv_to_array(
    const Allocator* alctr,
    const Node* head) {
  fcl_nullguard(head, "NULL pointer", NULL);

  size_t len = lv_length(head);
  const Allocator* a = __alctr_or_default(alctr);

  T* n = (T *)a->alloc(a, sizeof(T) * len);
  fcl_nullguard(n, "allocation failed", NULL);

  size_t i = 0;
  Node* node;
  lv_foreach(node, head) {
    n[i] = node->contents;
    i++;
  }

  return n;
}
/*                                                                           
 * Print the contents of a linked list, followed by a newline separator.      
 *                                                                           
 * Items are printed in forward order, wrapped in curly braces and separated 
 * by commas.                                                                 
 *                                                                           
 * Callback `int to_string(char* buf, size_t size, const T item)` should     
 * write the string representation of a single item (max size                
 * `LV_PRINTBUF`) to the buffer `buf`.                                       
 * Passing `NULL` instead prints each node's address via `%p`.              
 *                                                                           
 * Returns generic error codes `LV_OK` / `LV_FAIL`.            
 */                                                                          
static int lv_print(
    const Node* head,
    int (*to_str)(char* buf, size_t size, const T item)) {
  fcl_nullguard(head, "NULL pointer", LV_FAIL);

  char buffer[LV_PRINTBUF] = "\0";
  printf("{ ");

  Node* node, *last = head->prev;
  lv_foreach(node, head) {

    int printed = (to_str == NULL) ?
      snprintf(buffer, LV_PRINTBUF, "%p", node) :
      to_str(buffer, LV_PRINTBUF, node->contents);

      if (printed < 0) {
        fcl_log("string conversion failed");
        return LV_FAIL;
      }
      if (printed >= LV_PRINTBUF) {
        fcl_log("output truncated, maximum size allowed `LV_PRINTBUF`");
        return LV_FAIL;
      }

    if (node == last) {
      printf("%s }\n", buffer);
    } else {
      printf("%s, ", buffer);
    }
  }

  return LV_OK;
}

#endif
