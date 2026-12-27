#define FCL_ARRAYLIST_IMPL
#include "../arraylist.h"
#include <stdio.h>

ARRAYLIST_DEFINE(str, char *);
ARRAYLIST_DEFINE(char, char);
ARRAYLIST_DEFINE(int, int);
ARRAYLIST_DEFINE(void, void *);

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
  int *array = al_empty_int();
  al_push_int(&array, -3);
  al_push_int(&array, -2);
  al_push_int(&array, -1);
  al_push_int(&array, 0);
  al_push_int(&array, 1);
  al_push_int(&array, 2);
  al_push_int(&array, 3);
  al_push_int(&array, 4);
  puts("-> int arraylist:");
  al_print_int(array, int_to_str);

  char **words = al_empty_str();
  al_push_str(&words, "hello");
  al_push_str(&words, "world!");
  puts("-> cstring arraylist:");
  al_print_str(words, str_to_str);

  char *string = al_empty_char();
  al_push_char(&string, 'h');
  al_push_char(&string, 'e');
  al_push_char(&string, 'l');
  al_push_char(&string, 'l');
  al_push_char(&string, 'o');
  al_push_char(&string, ',');
  al_push_char(&string, ' ');
  al_push_char(&string, 'w');
  al_push_char(&string, 'o');
  al_push_char(&string, 'r');
  al_push_char(&string, 'l');
  al_push_char(&string, 'd');
  al_push_char(&string, '!');
  al_push_char(&string, '\0');
  puts("-> char arraylist:");
  al_print_char(string, char_to_str);
  puts("-> printing as string:");
  puts(string);

  puts("-> void* arraylist:");
  void **opaque = al_empty_void();
  al_push_void(&opaque, opaque);
  al_push_void(&opaque, main);
  al_print_void(opaque, NULL);

  puts("-> foreach macro:");
  int* p;
  al_foreach(p, array) {
      printf("%d ", *p);
  }
  puts("");

  puts("-> foreach index macro:");
  size_t i;
  al_iforeach(i, array) {
      printf("%zu: %d\t", i, array[i]);
  }
  puts("");

  al_free(array);
  al_free(opaque);
  al_free(words);
  al_free(string);

  return 0;
}
