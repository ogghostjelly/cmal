#include <stdio.h>
#include <stddef.h>
#include <stdbool.h>
#include <assert.h>
#include "types.h"
#include <stdlib.h>

String String_new(size_t capacity) {
  assert(capacity != 0);
  String string = {NULL, 0, capacity};
  return string;
}

const char *EMPTY = "";

const char *String_c_str(String *string) {
  if (string->ptr != NULL) {
    return string->ptr;
  } else {
    return EMPTY;
  }
}

void String_push_str(String *string, char *ptr, size_t max_len) {
  for (size_t i = 0; i < max_len; i++) {
    char *ch = ptr + sizeof(char) * i;
    if (*ch == '\0') {
      break;
    }
    String_push(string, *ch);
  }
}

void String_push(String *string, char value) {
  assert(string->len <= string->capacity);

  if (string->ptr == NULL || string->len >= string->capacity) {
    if (string->ptr != NULL) {
      string->capacity *= 2;
    }
    string->ptr = realloc(string->ptr, sizeof(char) * (string->capacity + 1));
  }

  char *next = string->ptr + sizeof(char) * string->len;
  *next = value;
  string->len += 1;

  char *eof = string->ptr + sizeof(char) * string->len;
  *eof = '\0';
}

List List_new(size_t capacity) {
  List list = {NULL, 0, capacity};
  return list;
}

MalVal *List_get(List *list, size_t index) {
  assert(index < list->len);
  assert(list->ptr != NULL);
  return list->ptr + sizeof(MalVal) * index;
}

void List_push(List *list, MalVal value) {
  assert(list->len <= list->capacity);

  if (list->len == list->capacity) {
    if (list->ptr != NULL) {
      list->capacity *= 2;
    }
    list->ptr = realloc(list->ptr, list->capacity * sizeof(MalVal));
  }

  MalVal *next = list->ptr + sizeof(MalVal) * list->len;
  *next = value;
  list->len += 1;
}
