#ifndef MAL_TYPES_H
#define MAL_TYPES_H 1

#include "intern.h"
#include "heap_string.h"
#include "config.h"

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
} MalValTag;

typedef struct MalVal MalVal;

const char* mal_type_name(MalValTag tag);
void mal_fmt(String* out, MalVal* value);
void mal_fprintf(FILE* stream, MalVal* value);

typedef struct Location {
    unsigned int line;
    unsigned int col;
    size_t byte_offset;
} Location;

typedef struct List {
    MalVal* ptr;
    size_t len;
    size_t capacity;
} List;

typedef List Vector;

List List_new(size_t capacity);
void List_free(List* list);

MalVal* List_get(List* list, size_t index);

void List_push(List* list, MalVal value);

typedef union MalValData {
    String string;
    InternString** symbol;
    InternString** keyword;
    bool boolean;
    long integer;
    double floating;
    List list;
    Vector vector;
    struct HashMap* map;

    /*Func(Option<String>, fn(&Env, MalArgs) -> MalRet),
      MalFunc {
          name: Option<String>,
          outer: Env,
          binds: Rc<Vec<String>>,
          rest_bind: Rc<RestBind>,
          body: Rc<Vec<MalVal>>,
          is_macro: bool,
      },
      Nil,*/
} MalValData;

struct MalVal {
    Location loc;
    MalValTag tag;
    MalValData data;
};

MalVal MalVal_new(MalValTag tag, MalValData data, Location loc);
void MalVal_free(MalVal* value);

#include "hashmap.h"

#endif // MAL_TYPES