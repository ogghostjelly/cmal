#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>
#include <ctype.h>
#include "reader.h"
#include "types.h"

#define PARSE_DELEGATE(name) Result (*name)(Reader * reader, void* value)

Reader Reader_construct(Intern* intern, const char* data, Location loc) {
    Reader reader;
    reader.intern = intern;
    reader.data = data;
    reader.loc = loc;
    return reader;
}

Reader Reader_new(Intern* intern, const char* data) {
    Location loc = {0, 0};
    Reader reader = Reader_construct(intern, data, loc);
    return reader;
}

char peek(Reader* reader) {
    assert(reader->loc.byte_offset <= strlen(reader->data));
    return *(reader->data + sizeof(char) * reader->loc.byte_offset);
}

char next(Reader* reader) {
    char token = peek(reader);
    if (token == '\n') {
        reader->loc.line += 1;
        reader->loc.col = 0;
    } else {
        reader->loc.col += 1;
    }
    reader->loc.byte_offset += 1;
    return token;
}

void skip(Reader* reader, size_t len) {
    for (int i = 0; i < len; i++) {
        next(reader);
    }
}

bool take(Reader* reader, char ch) {
    char token = peek(reader);
    if (token != ch) {
        return false;
    }
    next(reader);
    return true;
}

bool is_whitespace(char ch) {
    switch (ch) {
    case ' ':
    case '\n':
    case '\t':
    case '\r':
        return true;
    default:
        return false;
    }
}

bool is_symbol_like(char ch) {
    if (is_whitespace(ch)) {
        return false;
    }

    switch (ch) {
    case '(':
    case ')':
    case ']':
    case '[':
    case '{':
    case '}':
        return false;
    default:
        return true;
    }
}

void skip_any_whitespace(Reader* reader) {
    int i = 0;

    while (is_whitespace(peek(reader))) {
        assert(i++ < MAX_LOOP_SIZE /* Max loop size exceeded */);
        next(reader);
    }
}

Result read_value(Reader* reader, MalVal* value);

Result try_read(Reader* reader, void* value, PARSE_DELEGATE(fptr)) {
    Reader r = Reader_construct(reader->intern, reader->data, reader->loc);
    Result res = fptr(&r, value);
    if (res != OK) {
        return res;
    } else {
        *reader = r;
        return OK;
    }
}

Result read_map(Reader* reader, HashMap** map) {
    if (!take(reader, '{')) {
        return OK_MISSING;
    }

    *map = malloc(sizeof(HashMap));
    **map = HashMap_new(4);

    int i = 0;
    while (true) {
        assert(i < MAX_LOOP_SIZE);

        skip_any_whitespace(reader);

        if (peek(reader) == '}') {
            next(reader);
            return OK;
        }

        MalVal key;
        Result key_res = read_value(reader, &key);
        if (key_res != OK) {
            return key_res;
        }

        skip_any_whitespace(reader);

        MalVal value;
        Result value_res = read_value(reader, &value);
        if (value_res != OK) {
            return value_res;
        }

        HashMap_insert(*map, key, value);
    }
}

Result read_seq(Reader* reader, Vector* list, char open, char close) {
    if (!take(reader, open)) {
        return OK_MISSING;
    }

    *list = Vector_new(1);

    int i = 0;
    while (true) {
        assert(i++ < MAX_LOOP_SIZE);

        skip_any_whitespace(reader);

        if (peek(reader) == close) {
            next(reader);
            return OK;
        }

        MalVal value;
        Result res = read_value(reader, &value);
        if (res != OK) {
            return res;
        }

        Vector_push(list, value);
    }
}

Result read_list(Reader* reader, Vector* list) {
    Result res = read_seq(reader, list, '(', ')');
    if (res != OK) {
        return res;
    }

    // TODO: Could probably be optimized further
    // instead of allocating a new list maybe modify in place?
    Vector rev_list = Vector_new(list->capacity);
    for (int i = list->len - 1; i >= 0; i--) {
        Vector_push(&rev_list, list->ptr[i]);
    }
    if (list->ptr != NULL) {
        free(list->ptr);
    }
    *list = rev_list;

    return OK;
}

Result read_vec(Reader* reader, Vector* list) {
    return read_seq(reader, list, '[', ']');
}

StringSlice read_symbol_like(Reader* reader) {
    const char* ptr = reader->data + sizeof(char) * reader->loc.byte_offset;
    int len = 0;
    while (is_symbol_like(peek(reader)) && peek(reader) != '\0') {
        assert(len++ < MAX_LOOP_SIZE /* Max loop size exceeded */);
        next(reader);
    }

    return StringSlice_new(ptr, len);
}

// Check the the string slice starts with a number or a sign and then a number.
bool is_num(StringSlice slice) {
    if (slice.len > 0 && isdigit(slice.ptr[0])) {
        return true;
    } else if (slice.len > 1) {
        if (slice.ptr[0] != '-' && slice.ptr[0] != '+' && slice.ptr[0] != '.') {
            return false;
        }

        return isdigit(slice.ptr[1]);
    } else {
        return false;
    }
}

Result read_ident(Reader* reader, MalVal* value) {
    StringSlice slice = read_symbol_like(reader);

    if (is_num(slice)) {
        char* endptr;
        char* end = &slice.ptr[slice.len];
        MalValData data;

        data.integer = strtol(slice.ptr, &endptr, 10);
        if (endptr != slice.ptr && *endptr != '.') {
            if (endptr != end) {
                return ERR_PARSE_NUMBER;
            }

            *value = MalVal_new(integer, data, reader->loc);
            return OK;
        }

        data.floating = strtod(slice.ptr, &endptr);
        if (endptr != slice.ptr) {
            if (endptr != end) {
                return ERR_PARSE_NUMBER;
            }

            *value = MalVal_new(floating, data, reader->loc);
            return OK;
        }

        return ERR_PARSE_NUMBER;
    } else if (slice.ptr[0] == ':') {
        // Skip the ':'
        slice.ptr += sizeof(char);
        slice.len -= 1;

        MalValData data;
        data.keyword = intern(reader->intern, slice.ptr, slice.len);
        *value = MalVal_new(keyword, data, reader->loc);
        return OK;
    } else if (StringSlice_eq(slice, "nil")) {
        MalValData data;
        *value = MalVal_new(nil, data, reader->loc);
        return OK;
    } else if (StringSlice_eq(slice, "true")) {
        MalValData data;
        data.boolean = true;
        *value = MalVal_new(boolean, data, reader->loc);
        return OK;
    } else if (StringSlice_eq(slice, "false")) {
        MalValData data;
        data.boolean = false;
        *value = MalVal_new(boolean, data, reader->loc);
        return OK;
    } else {
        MalValData data;
        data.symbol = intern(reader->intern, slice.ptr, slice.len);
        *value = MalVal_new(symbol, data, reader->loc);
        return OK;
    }
}

Result read_string(Reader* reader, String* string) {
    if (!take(reader, '"')) {
        return OK_MISSING;
    }

    *string = String_new(1);

    int i = 0;

    while (true) {
        assert(i++ < MAX_LOOP_SIZE /* Max loop size exceeded */);

        char token = next(reader);
        switch (token) {
        case '\0':
            return ERR_EXPECTED_QUOTE;
        case '"':
            return OK;
        case '\\':
            switch (next(reader)) {
            case '\\':
                String_push(string, '\\');
                break;
            case '"':
                String_push(string, '"');
                break;
            case 'n':
                String_push(string, '\n');
                break;
            case 't':
                String_push(string, '\t');
                break;
            case 'r':
                String_push(string, '\r');
                break;
            default:
                return ERR_INVALID_ESCAPE_SEQUENCE;
            }
            break;
        default:
            String_push(string, token);
        }
    }
}

Result read_value(Reader* reader, MalVal* value) {
    value->loc = reader->loc;

    value->tag = list;
    Result list_res =
        try_read(reader, &value->data.list, (PARSE_DELEGATE()) read_list);
    if (list_res != OK_MISSING) {
        return list_res;
    }

    value->tag = vector;
    Result vec_res =
        try_read(reader, &value->data.vector, (PARSE_DELEGATE()) read_vec);
    if (vec_res != OK_MISSING) {
        return vec_res;
    }

    value->tag = map;
    Result map_res =
        try_read(reader, &value->data.map, (PARSE_DELEGATE()) read_map);
    if (map_res != OK_MISSING) {
        return map_res;
    }

    value->tag = string;
    Result string_res =
        try_read(reader, &value->data.string, (PARSE_DELEGATE()) read_string);
    if (string_res != OK_MISSING) {
        return string_res;
    }

    return try_read(reader, value, (PARSE_DELEGATE()) read_ident);
}