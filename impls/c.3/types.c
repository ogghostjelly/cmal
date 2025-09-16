#include <stdio.h>
#include <stddef.h>
#include <stdbool.h>
#include <assert.h>
#include "types.h"
#include <stdlib.h>

const char* mal_type_name(MalValTag tag) {
    switch (tag) {
    case string:
        return "string";
        break;
    case symbol:
        return "symbol";
        break;
    case keyword:
        return "keyword";
        break;
    case boolean:
        return "boolean";
        break;
    case integer:
        return "integer";
        break;
    case floating:
        return "floating";
        break;
    case list:
        return "list";
        break;
    case vector:
        return "vector";
        break;
    }
}

MalVal MalVal_new(MalValTag tag, MalValData data, Location loc) {
    MalVal value;
    value.data = data;
    value.loc = loc;
    value.tag = tag;
    return value;
}

List List_new(size_t capacity) {
    List list = {NULL, 0, capacity};
    return list;
}

MalVal* List_get(List* list, size_t index) {
    assert(index < list->len);
    assert(list->ptr != NULL);
    return list->ptr + sizeof(MalVal) * index;
}

void List_push(List* list, MalVal value) {
    assert(list->len <= list->capacity);

    if (list->len == list->capacity) {
        if (list->ptr != NULL) {
            list->capacity *= 2;
        }
        list->ptr = realloc(list->ptr, list->capacity * sizeof(MalVal));
    }

    MalVal* next = list->ptr + sizeof(MalVal) * list->len;
    *next = value;
    list->len += 1;
}
