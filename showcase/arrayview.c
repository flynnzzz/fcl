#define FCL_ARRAYVIEW_IMPL
#include "../arrayview.h"
#include <stdio.h>

ARRAYVIEW_DEFINE(str, char *);
ARRAYVIEW_DEFINE(char, char);
ARRAYVIEW_DEFINE(int, int);
ARRAYVIEW_DEFINE(void, void *);

static inline int int_to_str(char *buff, size_t size, const int item) {
  return snprintf(buff, size, "%d", item);
}
static inline int char_to_str(char *buff, size_t size, const char item) {
  return snprintf(buff, size, "%c", item);
}
static inline int str_to_str(char *buff, size_t size, const char *item) {
  return snprintf(buff, size, "%s", item);
}

int main() {
  int *array = av_empty_int();
  av_push_int(&array, -3);
  av_push_int(&array, -2);
  av_push_int(&array, -1);
  av_push_int(&array, 0);
  av_push_int(&array, 1);
  av_push_int(&array, 2);
  av_push_int(&array, 3);
  av_push_int(&array, 4);
  puts("-> int arrayview:");
  av_print_int(array, int_to_str);

  char **words = av_empty_str();
  av_push_str(&words, "hello");
  av_push_str(&words, "world!");
  puts("-> cstring arrayview:");
  av_print_str(words, str_to_str);

  char *string = av_empty_char();
  av_push_char(&string, 'h');
  av_push_char(&string, 'e');
  av_push_char(&string, 'l');
  av_push_char(&string, 'l');
  av_push_char(&string, 'o');
  av_push_char(&string, ',');
  av_push_char(&string, ' ');
  av_push_char(&string, 'w');
  av_push_char(&string, 'o');
  av_push_char(&string, 'r');
  av_push_char(&string, 'l');
  av_push_char(&string, 'd');
  av_push_char(&string, '!');
  av_push_char(&string, '\0');
  puts("-> char arrayview:");
  av_print_char(string, char_to_str);
  puts("-> printing as string:");
  puts(string);

  puts("-> void* arrayview:");
  void **opaque = av_empty_void();
  av_push_void(&opaque, opaque);
  av_push_void(&opaque, main);
  av_print_void(opaque, NULL);

  puts("-> foreach macro:");
  int* p;
  av_foreach(p, array) {
      printf("%d ", *p);
  }
  puts("");

  puts("-> foreach index macro:");
  size_t i;
  av_iforeach(i, array) {
      printf("%zu: %d\t", i, array[i]);
  }
  puts("");

  av_free(array);
  av_free(opaque);
  av_free(words);
  av_free(string);

  return 0;
}
