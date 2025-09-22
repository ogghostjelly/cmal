#include <stdio.h>
#include <stddef.h>
#include <stdbool.h>
#include <assert.h>
#include "types.h"
#include <stdlib.h>

void mal_fmt(String* out, const MalVal* value) {
    switch (value->tag) {
    case string:
        const char* s = String_c_str(&value->data.string);
        String_push(out, '"');
        for (int i = 0; s[i] != '\0'; i++) {
            assert(i < MAX_LOOP_SIZE);
            switch (s[i]) {
            case '\\':
                String_push_str(out, "\\\\");
                break;
            case '"':
                String_push_str(out, "\\\"");
                break;
            case '\n':
                String_push_str(out, "\\n");
                break;
            case '\t':
                String_push_str(out, "\\t");
                break;
            case '\r':
                String_push_str(out, "\\r");
                break;
            default:
                String_push(out, s[i]);
            }
        }
        String_push(out, '"');
        break;
    case symbol:
        String_push_str(out, (*value->data.symbol)->key);
        break;
    case keyword:
        String_push(out, ':');
        String_push_str(out, (*value->data.keyword)->key);
        break;
    case boolean:
        if (value->data.boolean) {
            String_push_str(out, "true");
        } else {
            String_push_str(out, "false");
        }
        break;
    case integer:
        char intbuf[100];
        snprintf(intbuf, sizeof(intbuf), "%ld", value->data.integer);
        String_push_str(out, intbuf);
        break;
    case floating:
        char floatbuf[100];
        int len =
            snprintf(floatbuf, sizeof(floatbuf), "%lf", value->data.floating);

        // Strip trailing zeroes
        int i = len - 1;
        assert(i < MAX_LOOP_SIZE);
        for (; i >= 0; i--) {
            if (floatbuf[i] != '0') {
                break;
            } else {
                floatbuf[i] = '\0';
            }
        }

        String_push_str(out, floatbuf);
        break;
    case list:
        String_push_str(out, "(");
        for (int i = value->data.list.len - 1; i >= 0; i--) {
            mal_fmt(out, &value->data.list.ptr[i]);
            if (i != 0) {
                String_push(out, ' ');
            }
        }
        String_push_str(out, ")");
        break;
    case vector:
        String_push(out, '[');
        for (int i = 0; i < value->data.vector.len; i++) {
            if (i != 0) {
                String_push(out, ' ');
            }
            mal_fmt(out, &value->data.vector.ptr[i]);
        }
        String_push(out, ']');
        break;
    case map:
        String_push(out, '{');
        bool first = true;
        assert(value->data.map->capacity < MAX_LOOP_SIZE);
        for (int i = 0; i < value->data.map->capacity; i++) {
            Bucket* bucket = value->data.map->arr[i];
            if (bucket == NULL) {
                continue;
            }

            if (first) {
                first = false;
            } else {
                String_push(out, ' ');
            }

            mal_fmt(out, &bucket->key);
            String_push(out, ' ');
            mal_fmt(out, &bucket->value);
        }
        String_push(out, '}');
        break;
    case nil:
        String_push_str(out, "nil");
        break;
    case builtin:
        String_push_str(out, "#<function:");
        String_push_str(out, (*value->data.builtin.name)->key);
        String_push(out, '>');
        break;
    default:
        fprintf(stderr, "culprit tag id: %d\n", value->tag);
        assert(0 && "unknown tag type");
        break;
    }
}

void mal_fprintf(FILE* stream, const MalVal* value) {
    String s = String_new(1);
    mal_fmt(&s, value);
    fprintf(stream, "%s", s.ptr);
    String_free(&s);
}

const char* mal_type_name(MalValTag tag) {
    switch (tag) {
    case string:
        return "string";
    case symbol:
        return "symbol";
    case keyword:
        return "keyword";
    case boolean:
        return "boolean";
    case integer:
        return "integer";
    case floating:
        return "floating";
    case list:
        return "list";
    case vector:
        return "vector";
    case map:
        return "map";
    case nil:
        return "nil";
    case builtin:
        return "function";
    default:
        assert(0 && tag && "unknown tag type");
    }
}

MalVal MalVal_new(MalValTag tag, MalValData data, Location loc) {
    MalVal value;
    value.data = data;
    value.loc = loc;
    value.tag = tag;
    return value;
}

void MalVal_free(MalVal* value) {
    switch (value->tag) {
    case string:
        String_free(&value->data.string);
        break;
    case symbol:
        InternString_free(value->data.symbol);
        break;
    case keyword:
        InternString_free(value->data.keyword);
        break;
    case list:
        Vector_free(&value->data.list);
        break;
    case vector:
        Vector_free(&value->data.vector);
        break;
    case map:
        HashMap_free(value->data.map);
        free(value->data.map);
        break;
    case nil:
    case boolean:
    case integer:
    case floating:
    case builtin:
        break;
    default:
        assert(0 && value->tag && "unknown tag type");
        break;
    }
}

Vector Vector_new(size_t capacity) {
    assert(capacity != 0);
    Vector list = {NULL, 0, capacity};
    return list;
}

void Vector_free(Vector* list) {
    for (int i = 0; i < list->len; i++) {
        MalVal_free(&list->ptr[i]);
    }
    free(list->ptr);
}

MalVal* Vector_get(Vector* list, size_t index) {
    assert(index < list->len);
    assert(list->ptr != NULL);
    return &list->ptr[index];
}

MalVal Vector_pop(Vector* list) {
    assert(list->len > 0 && list->ptr != NULL);
    list->len -= 1;
    return list->ptr[list->len];
}

void Vector_push(Vector* list, MalVal value) {
    assert(list->len <= list->capacity);

    if (list->ptr == NULL || list->len == list->capacity) {
        if (list->ptr != NULL) {
            list->capacity *= 2;
        }
        list->ptr = realloc(list->ptr, list->capacity * sizeof(MalVal));
    }

    MalVal* next = &list->ptr[list->len];
    *next = value;
    list->len += 1;
}
