#include <stdio.h>
#include <assert.h>
#include "result.h"

const char* mal_errmsg(Result res) {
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
    case ERR_SYMBOL_NOT_FOUND:
        return "Symbol not found";
    default:
        fprintf(stderr, "err: %d\n", res);
        assert(0 && "unknown error type");
    }
}