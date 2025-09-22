#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>
#include <ctype.h>
#include <errno.h>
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

char peek(Reader* reader) {
    assert(reader->loc.byte_offset <= strlen(reader->data));
    return reader->data[reader->loc.byte_offset];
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

bool take_str(Reader* reader, char* pat) {
    int i;
    for (i = 0; pat[i] != '\0'; i++) {
        assert(i < MAX_LOOP_SIZE);
        char ch = reader->data[reader->loc.byte_offset + i];
        if (ch != pat[i] || ch == '\0') {
            return false;
        }
    }
    for (int j = 0; j < i; j++) {
        next(reader);
    }
    return true;
}

bool is_whitespace(char ch) {
    switch (ch) {
    case ' ':
    case '\n':
    case '\t':
    case '\r':
    case ',': // in mal commas are whitespace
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
        } else if (peek(reader) == '\0') {
            return ERR_EOF;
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
        } else if (peek(reader) == '\0') {
            return ERR_EOF;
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
    const char* ptr = &reader->data[reader->loc.byte_offset];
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
        const char* end = &slice.ptr[slice.len];
        MalValData data;

        errno = 0;
        data.integer = strtol(slice.ptr, &endptr, 10);
        if (errno != 0) {
            return ERR_PARSE_NUMBER;
        }
        if (endptr == end && *endptr != '.') {
            *value = MalVal_new(integer, data, reader->loc);
            return OK;
        }

        errno = 0;
        data.floating = strtod(slice.ptr, &endptr);
        if (errno != 0) {
            return ERR_PARSE_NUMBER;
        }
        if (endptr == end) {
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
        assert(slice.len != 0);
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
            return ERR_EOF;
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

Result parse_shorthand(Reader* reader, MalVal* out, char* name) {
    Vector ls = Vector_new(2);

    MalVal value;
    Result res = read_value(reader, &value);
    if (res != OK) {
        return res;
    }

    Vector_push(&ls, value);
    MalVal n;
    n.loc = reader->loc;
    n.tag = symbol;
    n.data.symbol = intern(reader->intern, name, strlen(name));
    Vector_push(&ls, n);

    out->loc = reader->loc;
    out->tag = list;
    out->data.list = ls;
    return OK;
}

Result read_value_or_none(Reader* reader, MalVal* value) {
    value->loc = reader->loc;
    value->tag = nil;

    if (take(reader, ';')) {
        while (peek(reader) != '\n' && peek(reader) != '\0') {
            next(reader);
        }
        skip_any_whitespace(reader);
        return OK_MISSING;
    }

    if (take_str(reader, "~@")) {
        return parse_shorthand(reader, value, "splice-unquote");
    } else if (take(reader, '@')) {
        return parse_shorthand(reader, value, "deref");
    } else if (take(reader, '\'')) {
        return parse_shorthand(reader, value, "quote");
    } else if (take(reader, '`')) {
        return parse_shorthand(reader, value, "quasiquote");
    } else if (take(reader, '~')) {
        return parse_shorthand(reader, value, "unquote");
    }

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

    value->tag = nil;
    return try_read(reader, value, (PARSE_DELEGATE()) read_ident);
}

Result read_value(Reader* reader, MalVal* value) {
    int i = 0;
    while (true) {
        Result res = read_value_or_none(reader, value);
        if (res == OK) {
            return OK; // All good, let's return OK!
        } else if (res == OK_MISSING) {
            continue; // The value was a comment, try again!
        } else {
            return res; // Oh no, an error!
        }
        assert(i++ < MAX_LOOP_SIZE);
    }
}

Reader Reader_new(Intern* intern, const char* data) {
    Location loc = {0, 0, 0, false};
    Reader reader = Reader_construct(intern, data, loc);
    skip_any_whitespace(&reader);
    return reader;
}

const char* Reader_errmsg(Result res) {
    switch (res) {
    case OK:
        return "OK";
    case ERR:
        return "FAIL";
    case OK_MISSING:
        return "NONE";
    case ERR_INVALID_ESCAPE_SEQUENCE:
        return "Invalid escape sequence in string";
    case ERR_PARSE_NUMBER:
        return "Couldn't parse number";
    case ERR_EOF:
        return "Unexpected EOF";
    default:
        fprintf(stderr, "err: %d\n", res);
        assert(0 && "unknown error type");
    }
}