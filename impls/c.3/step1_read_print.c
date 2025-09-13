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

  Intern interner = Intern_new();

  while (true) {
    StringSlice before = StringSlice_from_c_str("My interned string!");
    InternString *s1 = intern(&interner, before);
    printf("%s (%d) (%d)\n", String_c_str(&s1->string), s1->ref_count,
           Intern_len(&interner));
    InternString *s2 = intern(&interner, before);
    printf("%s (%d) (%d)\n", String_c_str(&s2->string), s2->ref_count,
           Intern_len(&interner));
    InternString *s3 = intern(&interner, before);
    printf("%s (%d) (%d)\n", String_c_str(&s3->string), s3->ref_count,
           Intern_len(&interner));
    InternString *s4 =
        intern(&interner, StringSlice_from_c_str("A new interned string!"));
    printf("%s (%d) (%d)\n", String_c_str(&s4->string), s4->ref_count,
           Intern_len(&interner));

    char *inp = readline("user> ");
    add_history(inp);
    Reader reader = Reader_new(&interner, inp);
    String string = String_new(8);
    Result res = read_string(&reader, &string);
    printf("res: %d\n", res);
    printf("%s\n", String_c_str(&string));
    rep(inp);
    free(inp);
  }
}
