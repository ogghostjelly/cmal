#ifndef MAL_TYPES_H
#define MAL_TYPES_H 1

#include "intern.h"
#include "heap_string.h"
#include "config.h"
#include "result.h"

typedef enum MalValTag {
    nil,
    string,
    symbol,
    keyword,
    boolean,
    integer,
    floating,
    list,
    vector,
    map,
    builtin,
} MalValTag;

typedef struct MalVal MalVal;

const char* mal_type_name(MalValTag tag);
void mal_fmt(String* out, const MalVal* value);
void mal_fprintf(FILE* stream, const MalVal* value);

typedef struct Location {
    unsigned int line;
    unsigned int col;
    size_t byte_offset;
    bool builtin;
} Location;

typedef struct Vector {
    MalVal* ptr;
    size_t len;
    size_t capacity;
} Vector;

/// Exactly like a Vector but elements are stored backwards,
/// for O(1) popping from the start instead of the end.
typedef Vector List;

Vector Vector_new(size_t capacity);
void Vector_free(Vector* list);

MalVal* Vector_get(Vector* list, size_t index);

void Vector_push(Vector* list, MalVal value);

typedef struct Env Env;

typedef void (*BuiltinDelegate)(Env* env, List* args, MalVal* ret);

typedef struct Builtin {
    BuiltinDelegate fptr;
    InternString** name;
} Builtin;

typedef union MalValData {
    String string;
    InternString** symbol;
    InternString** keyword;
    bool boolean;
    long integer;
    double floating;
    Vector list;
    Vector vector;
    struct HashMap* map;
    Builtin builtin;

    /*MalFunc {
          name: Option<String>,
          outer: Env,
          binds: Rc<Vec<String>>,
          rest_bind: Rc<RestBind>,
          body: Rc<Vec<MalVal>>,
          is_macro: bool,
      },*/
} MalValData;

struct MalVal {
    Location loc;
    MalValTag tag;
    MalValData data;
};

MalVal MalVal_new(MalValTag tag, MalValData data, Location loc);
void MalVal_free(MalVal* value);
MalVal Vector_pop(Vector* list);

#include "hashmap.h"

#endif // MAL_TYPES