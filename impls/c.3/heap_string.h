#ifndef HEAP_STRING_H
#define HEAP_STRING_H

#include <stdlib.h>

typedef struct String {
  char *ptr;
  size_t len;
  size_t capacity;
} String;

typedef struct StringSlice {
  char *ptr;
  size_t len;
} StringSlice;

String String_new(size_t capacity);

void String_push(String *string, char value);

const char *String_c_str(String *string);

void String_push_slice(String *string, StringSlice slice);

StringSlice StringSlice_from_c_str(char *ptr);

#endif // HEAP_STRING_H