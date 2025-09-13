#include "types.h"

#define BUFFER_SIZE 256

typedef enum Result {
  OK_MISSING,
  OK,
  ERR_INVALID_ESCAPE_SEQUENCE,
  ERR_EXPECTED_QUOTE
} Result;

typedef struct Reader {
  Intern *intern;
  const char *data;
  Location loc;
} Reader;

Reader Reader_new(Intern *intern, const char *data);

Result read_string(Reader *reader, String *string);
MalVal read_ident(Reader *reader);