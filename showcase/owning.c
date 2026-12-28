/*
 * Dealing with 'non-owningness'.
 */
#define FCL_ARRAYVIEW_IMPL
#include "../arrayview.h"

struct box_t { int* p; };
ARRAYVIEW_DEFINE(box, struct box_t *);

static void av_free_obj(struct box_t** array) {
  struct box_t** ptr;
  av_foreach(ptr, array) {
    struct box_t* box_ptr = *ptr;
    free(box_ptr->p);
    free(box_ptr);
  }
  av_free(array);
}

int main () {
  struct box_t** array = av_empty_box();

  for (int i = 0; i < 10; i++) {
    struct box_t* new_box =
      (struct box_t*)malloc(sizeof(struct box_t));
    int* ptr = (int*)malloc(sizeof(int));

    *ptr = i;
    new_box->p = ptr;

    av_push_box(&array, new_box);
  }

  /* logic logic logic... */

  av_free_obj(array);

  /* all leaks prevented! */

  return 0;
}
