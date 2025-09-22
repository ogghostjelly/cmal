#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "env.h"

void Env_set(Env* this, MalVal key, MalVal value) {
    return HashMap_insert(this->map, key, value);
}

MalVal* Env_get(Env* this, const MalVal* key) {
    MalVal* value = HashMap_get(this->map, key);
    if (value == NULL) {
        MalVal* x = malloc(sizeof(MalVal));
        x->loc = key->loc;
        x->tag = nil;
        return x;
    }
    return value;
}

void mkbuiltin(Env* this, const char* name, BuiltinDelegate fptr) {
    InternString** intern_name = intern(this->interner, name, strlen(name));

    MalVal k;
    k.tag = symbol;
    k.data.symbol = InternString_clone(intern_name);
    Location kloc = {0, 0, 0, true};
    k.loc = kloc;

    MalVal v;
    v.tag = builtin;
    Location vloc = {0, 0, 0, true};
    v.loc = vloc;
    Builtin vdata;
    vdata.fptr = fptr;
    vdata.name = intern_name;
    v.data.builtin = vdata;

    Env_set(this, k, v);
}

bool is_number_type(MalVal* value) {
    return value->tag == floating || value->tag == integer;
}

void math(Env* env,
          List* args,
          MalVal* ret,
          double (*apply_floating)(double, double),
          long (*apply_integer)(long, long)) {
    MalVal accum = Vector_pop(args);
    assert(is_number_type(&accum));

    for (int i = args->len - 1; i >= 0; i--) {
        MalVal* value = &args->ptr[i];
        assert(is_number_type(value));

        if (accum.tag == floating && value->tag == floating) {
            accum.data.floating =
                apply_floating(accum.data.floating, value->data.floating);
        } else if (accum.tag == floating && value->tag == integer) {
            accum.data.floating = apply_floating(accum.data.floating,
                                                 (double) value->data.integer);
        } else if (accum.tag == integer && value->tag == floating) {
            long x = accum.data.integer;
            accum.tag = floating;
            accum.data.floating =
                apply_floating((double) x, value->data.floating);
        } else if (accum.tag == integer && value->tag == integer) {
            accum.data.integer =
                apply_integer(accum.data.integer, value->data.integer);
        }
    }

    *ret = accum;
}

#define MATH(name, op)                                                         \
    double __math_##name##_floating(double a, double b) {                      \
        return a op b;                                                         \
    }                                                                          \
    long __math_##name##_integer(long a, long b) {                             \
        return a op b;                                                         \
    }                                                                          \
    void ns_##name(Env* env, List* args, MalVal* ret) {                        \
        math(env,                                                              \
             args,                                                             \
             ret,                                                              \
             __math_##name##_floating,                                         \
             __math_##name##_integer);                                         \
    }

MATH(add, +)
MATH(sub, -)
MATH(mul, *)
MATH(div, /)

void EVAL(Env* this, MalVal* value) {
    switch (value->tag) {
    case symbol:
        *value = *Env_get(this, value);
        break;
    case list:
        List* list = &value->data.list;
        if (list->len != 0) {
            assert(list->len < MAX_LOOP_SIZE);
            for (int i = list->len - 1; i >= 0; i--) {
                EVAL(this, &list->ptr[i]);
            }

            MalVal fn = Vector_pop(list);
            assert(fn.tag == builtin);

            fn.data.builtin.fptr(this, list, value);
        }
        break;
    case vector:
        Vector* vector = &value->data.vector;
        if (vector->len != 0) {
            assert(vector->len < MAX_LOOP_SIZE);
            for (int i = 0; i < vector->len; i++) {
                EVAL(this, &vector->ptr[i]);
            }
        }
        break;
    case map:
        HashMap* map = value->data.map;
        assert(map->capacity < MAX_LOOP_SIZE);
        for (int i = 0; i < map->capacity; i++) {
            Bucket* bucket = map->arr[i];
            if (bucket == NULL) {
                continue;
            }

            EVAL(this, &bucket->key);
            EVAL(this, &bucket->value);
        }
        break;
    case builtin:
    case nil:
    case string:
    case keyword:
    case boolean:
    case integer:
    case floating:
        break;
    }
}

Env Env_new(Intern* interner) {
    Env env;
    env.interner = interner;
    env.map = malloc(sizeof(HashMap));
    *env.map = HashMap_new(4);
    mkbuiltin(&env, "+", (BuiltinDelegate) ns_add);
    mkbuiltin(&env, "-", (BuiltinDelegate) ns_sub);
    mkbuiltin(&env, "*", (BuiltinDelegate) ns_mul);
    mkbuiltin(&env, "/", (BuiltinDelegate) ns_div);
    return env;
}

void Env_free(Env* env) {
    HashMap_free(env->map);
    free(env->map);
}