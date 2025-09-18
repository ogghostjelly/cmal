#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <readline/readline.h>
#include <readline/history.h>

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

    while (true) {
        const char* inp = readline("user> ");
        add_history(inp);
        printf("%s\n", rep(inp));
        free(inp);
    }
}