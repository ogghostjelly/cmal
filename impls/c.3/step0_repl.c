#include <stdio.h>
#include <stdlib.h>
#include <readline/readline.h>
#include <readline/history.h>

#define TRUE 1
#define FALSE 0
#define BOOL char

const char *READ(const char *x) { return x; }
const char *EVAL(const char *x) { return x; }
const char *PRINT(const char *x) { return x; }
const char *rep(const char *x) { return PRINT(EVAL(READ(x))); }

int main() {
  using_history();

  while (TRUE) {
    const char *inp = readline("user> ");
    add_history(inp);
    rep(inp);
    free(inp);
  }
}