#include "heap_string.h"
#include <stdio.h>
#include <stdlib.h>
#include "config.h"
#include <assert.h>
#include <string.h>
#include <stdbool.h>

// TODO: add a `String_reserve(size_t n)` function to ensure that there is at
// least `n` chars of space in the string.

String String_new(size_t capacity) {
    String string = {NULL, 0, capacity};
    return string;
}

void String_free(String* value) {
    free(value->ptr);
}

const char* EMPTY = "";

const char* String_c_str(String* string) {
    if (string->ptr != NULL) {
        return string->ptr;
    } else {
        return EMPTY;
    }
}

StringSlice StringSlice_from_c_str(const char* ptr) {
    return StringSlice_new(ptr, strlen(ptr));
}

StringSlice StringSlice_new(const char* ptr, size_t len) {
    StringSlice slice = {ptr, len};
    return slice;
}

bool StringSlice_eq(StringSlice slice, const char* value) {
    assert(slice.len < MAX_LOOP_SIZE);
    int i;
    for (i = 0; i < slice.len; i++) {
        if (slice.ptr[i] != value[i]) {
            return false;
        } else if (value[i] == '\0') {
            return false;
        }
    }
    return value[i] == '\0';
}

void String_push_str(String* string, const char* ptr) {
    for (int i = 0; ptr[i] != '\0'; i++) {
        assert(i < MAX_LOOP_SIZE);
        String_push(string, ptr[i]);
    }
}

void String_push_slice(String* string, StringSlice slice) {
    assert(slice.len < MAX_LOOP_SIZE);
    for (int i = 0; i < slice.len; i++) {
        String_push(string, slice.ptr[i]);
    }
}

void String_push(String* string, char value) {
    assert(value != '\0');
    assert(string->len <= string->capacity);

    if (string->ptr == NULL || string->len >= string->capacity) {
        if (string->ptr != NULL) {
            string->capacity *= 2;
        }
        size_t size = sizeof(char) * (string->capacity + 1);
        string->ptr = realloc(string->ptr, size);
    }

    char* next = string->ptr + sizeof(char) * string->len;
    *next = value;
    string->len += 1;

    char* eof = string->ptr + sizeof(char) * string->len;
    *eof = '\0';
}