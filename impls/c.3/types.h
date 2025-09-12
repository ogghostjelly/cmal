#ifndef MAL_TYPES
#define MAL_TYPES

typedef enum MalValTag { string, symbol } MalValTag;

typedef struct MalVal MalVal;

typedef struct Location {
  unsigned int line;
  unsigned int col;
  size_t byte_offset;
} Location;

typedef struct String {
  char *ptr;
  size_t len;
  size_t capacity;
} String;

String String_new(size_t capacity);

void String_push(String *string, char value);

const char *String_c_str(String *string);

typedef struct List {
  MalVal *ptr;
  size_t len;
  size_t capacity;
} List;

typedef List Vector;

List List_new(size_t capacity);

MalVal *List_get(List *list, size_t index);

void List_push(List *list, MalVal value);

typedef union MalValData {
  String string;
  char *symbol;
  char *keyword;
  bool boolean;
  int integer;
  double floating;
  String list;
  Vector vector;

  /*Map(Rc<HashMap<MapKey, MalVal>>),
    Func(Option<String>, fn(&Env, MalArgs) -> MalRet),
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

#endif // MAL_TYPES