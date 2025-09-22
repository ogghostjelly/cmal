#ifndef ENV_H
#define ENV_H 1

#include "types.h"

typedef struct Env {
    Intern* interner;
    struct HashMap* map;
} Env;

Env Env_new(Intern* interner);
void EVAL(Env* this, MalVal* value);

#endif // ENV_H