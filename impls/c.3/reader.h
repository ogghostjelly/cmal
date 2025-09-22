#include "types.h"

#define BUFFER_SIZE 256

typedef struct Reader {
    Intern* intern;
    const char* data;
    Location loc;
} Reader;

Reader Reader_new(Intern* intern, const char* data);

Result read_string(Reader* reader, String* string);
Result read_ident(Reader* reader, MalVal* value);
Result read_list(Reader* reader, Vector* list);
Result read_vec(Reader* reader, Vector* list);
Result read_value_or_none(Reader* reader, MalVal* value);
Result read_value(Reader* reader, MalVal* value);
