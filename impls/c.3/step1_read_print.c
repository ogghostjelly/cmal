#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <readline/readline.h>
#include <readline/history.h>
#include "types.h"
#include "reader.h"

const char *READ(const char *x) { return x; }
const char *EVAL(const char *x) { return x; }
const char *PRINT(const char *x) { return x; }
const char *rep(const char *x) { return PRINT(EVAL(READ(x))); }

int main() {
  using_history();

  while (true) {
    char *inp = readline("user> ");
    add_history(inp);
    Reader reader = Reader_new(inp);
    String string = String_new(8);
    Result res = read_string(&reader, &string);
    printf("res: %d\n", res);
    printf("%s\n", String_c_str(&string));
    rep(inp);
    free(inp);
  }
}
