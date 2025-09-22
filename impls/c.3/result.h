typedef enum Result {
    OK,
    ERR,

    // Reader
    OK_MISSING,
    ERR_INVALID_ESCAPE_SEQUENCE,
    ERR_PARSE_NUMBER,
    ERR_EOF,

    // Eval
    ERR_SYMBOL_NOT_FOUND,
} Result;

const char* mal_errmsg(Result res);