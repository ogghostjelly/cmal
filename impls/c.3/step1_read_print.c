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
        add_history(inp);
        Reader reader = Reader_new(&interner, inp);
        MalVal value;
        Result res = read_value(&reader, &value);
        if (res == OK) {
            printf("%s> ", mal_type_name(value.tag));
            mal_fprintf(stdout, &value);
            printf("\n");
        } else {
            printf("err: %d\n", res);
        }
        rep(inp);
        free(inp);
    }

    Intern_free(&interner);
}
