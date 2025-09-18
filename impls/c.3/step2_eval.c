#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <readline/readline.h>
#include <readline/history.h>
#include <assert.h>
#include "types.h"
#include "reader.h"

const char* READ(const char* x) {
    return x;
}
const char* EVAL(const char* x) {
    return x;
}
const char* PRINT(const char* x) {
    return x;
}
const char* rep(const char* x) {
    return PRINT(EVAL(READ(x)));
}

int main() {
    using_history();

    Intern interner = Intern_construct(16);

    while (true) {
        char* inp = readline("user> ");
        if (*inp == '\0') {
            continue;
        }

        add_history(inp);
        Reader reader = Reader_new(&interner, inp);
        MalVal value;
        Result res = read_value_or_none(&reader, &value);
        if (res == OK) {
            mal_fprintf(stdout, &value);
            printf("\n");
        } else if (res != OK_MISSING) {
            printf("err: %s\n", Reader_errmsg(res));
        }
        MalVal_free(&value);
        rep(inp);
        free(inp);
    }

    Intern_free(&interner);
}
