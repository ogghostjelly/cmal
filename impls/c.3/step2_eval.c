#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <readline/readline.h>
#include <readline/history.h>
#include <assert.h>
#include "types.h"
#include "env.h"
#include "reader.h"

int main() {
    using_history();

    Intern interner = Intern_construct(16);
    Env env = Env_new(&interner);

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
            Result res = EVAL(&env, &value);
            if (res == OK) {
                mal_fprintf(stdout, &value);
                printf("\n");
            } else {
                printf("err: %s\n", mal_errmsg(res));
            }
        } else if (res != OK_MISSING) {
            printf("err: %s\n", mal_errmsg(res));
        }
        MalVal_free(&value);
        free(inp);
    }

    Intern_free(&interner);
}
