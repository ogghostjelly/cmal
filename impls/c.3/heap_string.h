#ifndef HEAP_STRING_H
#define HEAP_STRING_H

#include <stdlib.h>
#include <stdbool.h>

typedef struct String {
    char* ptr;
    size_t len;
    size_t capacity;
} String;

typedef struct StringSlice {
    const char* ptr;
    size_t len;
} StringSlice;

String String_new(size_t capacity);
void String_free(String* value);

void String_push(String* string, char value);

const char* String_c_str(String* string);

void String_push_slice(String* string, StringSlice slice);
void String_push_str(String* string, const char* ptr);

StringSlice StringSlice_from_c_str(const char* ptr);
StringSlice StringSlice_new(const char* ptr, size_t len);
bool StringSlice_eq(StringSlice slice, const char* value);

#endif // HEAP_STRING_H