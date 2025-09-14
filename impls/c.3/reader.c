#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>
#include "reader.h"
#include "types.h"

// [x] string
// [x] keyword
// [x] symbol
// [x] boolean
// [ ] integer
// [ ] floating
// [ ] list
// [ ] vector
// [ ] map

Reader Reader_new(Intern *intern, const char *data) {
  Reader reader = {intern, data, {0, 0}};
  printf("create reader: %s\n", reader.data);
  printf("create reader: %ld\n", reader.loc.byte_offset);
  return reader;
}

char peek(Reader *reader) {
  assert(reader->loc.byte_offset <= strlen(reader->data));
  return *(reader->data + sizeof(char) * reader->loc.byte_offset);
}

char next(Reader *reader) {
  char token = peek(reader);
  if (token == '\n') {
    reader->loc.line += 1;
    reader->loc.col = 0;
  } else {
    reader->loc.col += 1;
  }
  reader->loc.byte_offset += 1;
  return token;
}

void skip(Reader *reader, size_t len) {
  for (int i = 0; i < len; i++) {
    next(reader);
  }
}

bool take(Reader *reader, char ch) {
  char token = peek(reader);
  if (token != ch) {
    return false;
  }
  next(reader);
  return true;
}

bool is_whitespace(char ch) {
  switch (ch) {
  case ' ':
    return true;
  case '\n':
    return true;
  case '\t':
    return true;
  case '\r':
    return true;
  default:
    return false;
  }
}

void skip_any_whitespace(Reader *reader) {
  int i = 0;

  while (is_whitespace(peek(reader))) {
    assert(i++ < MAX_LOOP_SIZE /* Max loop size exceeded */);
    next(reader);
  }
}

Result read_seq(Reader *reader, char open, char close, List *list) {
  if (!take(reader, open)) {
    return OK_MISSING;
  }

  skip_any_whitespace(reader);

  // TODO
}

StringSlice read_symbol_like(Reader *reader) {
  char *ptr = reader->data + sizeof(char) * reader->loc.byte_offset;
  int len = 0;
  while (!is_whitespace(peek(reader)) && peek(reader) != '\0') {
    assert(len++ < MAX_LOOP_SIZE /* Max loop size exceeded */);
    next(reader);
  }

  return StringSlice_new(ptr, len);
}

MalVal read_ident(Reader *reader) {
  StringSlice slice = read_symbol_like(reader);

  if (*slice.ptr == ':') {
    // Skip the ':'
    slice.ptr += sizeof(char);
    slice.len -= 1;

    MalValData data;
    data.keyword = intern(reader->intern, slice.ptr, slice.len);
    return MalVal_new(keyword, data, reader->loc);
  } else if (StringSlice_eq(slice, "true")) {
    MalValData data;
    data.boolean = true;
    return MalVal_new(boolean, data, reader->loc);
  } else if (StringSlice_eq(slice, "false")) {
    MalValData data;
    data.boolean = false;
    return MalVal_new(boolean, data, reader->loc);
  } else {
    MalValData data;
    data.symbol = intern(reader->intern, slice.ptr, slice.len);
    return MalVal_new(symbol, data, reader->loc);
  }
}

Result read_string(Reader *reader, String *string) {
  if (!take(reader, '"')) {
    return OK_MISSING;
  }

  int i = 0;

  while (true) {
    assert(i++ < MAX_LOOP_SIZE /* Max loop size exceeded */);

    char token = next(reader);
    switch (token) {
    case '\0':
      return ERR_EXPECTED_QUOTE;
    case '"':
      return OK;
    case '\\':
      switch (next(reader)) {
      case '\\':
        String_push(string, '\\');
        break;
      case '"':
        String_push(string, '"');
        break;
      case 'n':
        String_push(string, '\n');
        break;
      case 't':
        String_push(string, '\t');
        break;
      case 'r':
        String_push(string, '\r');
        break;
      default:
        return ERR_INVALID_ESCAPE_SEQUENCE;
      }
      break;
    default:
      String_push(string, token);
    }
  }
}
