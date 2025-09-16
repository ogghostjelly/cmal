#include "heap_string.h"
#include <stdio.h>
#include <stdlib.h>
#include "config.h"
#include <assert.h>
#include <string.h>
#include <stdbool.h>

String String_new(size_t capacity) {
    String string = {NULL, 0, capacity};
    return string;
}

const char* EMPTY = "";

const char* String_c_str(String* string) {
    if (string->ptr != NULL) {
        return string->ptr;
    } else {
        return EMPTY;
    }
}

StringSlice StringSlice_from_c_str(char* ptr) {
    return StringSlice_new(ptr, strlen(ptr));
}

StringSlice StringSlice_new(char* ptr, size_t len) {
    StringSlice slice = {ptr, len};
    return slice;
}

bool StringSlice_eq(StringSlice slice, char* value) {
    assert(slice.len < MAX_LOOP_SIZE);
    for (int i = 0; i < slice.len; i++) {
        char* a = slice.ptr + i * sizeof(char);
        char* b = value + i * sizeof(char);

        if (*a != *b) {
            return false;
        } else if (*b == '\0') {
            return false;
        }
    }
    return true;
}

void String_push_slice(String* string, StringSlice slice) {
    assert(slice.len < MAX_LOOP_SIZE);

    for (int i = 0; i < slice.len; i++) {
        char* ch = slice.ptr + i * sizeof(char);
        String_push(string, *ch);
    }
}

void String_push(String* string, char value) {
    assert(string->len <= string->capacity);

    if (string->ptr == NULL || string->len >= string->capacity) {
        if (string->ptr != NULL) {
            string->capacity *= 2;
        }
        string->ptr =
            realloc(string->ptr, sizeof(char) * (string->capacity + 1));
    }

    char* next = string->ptr + sizeof(char) * string->len;
    *next = value;
    string->len += 1;

    char* eof = string->ptr + sizeof(char) * string->len;
    *eof = '\0';
}