#ifndef INTERN_H
#define INTERN_H

#include "heap_string.h"

typedef struct InternString {
  String string;
  unsigned int ref_count;
} InternString;

typedef struct InternNode InternNode;

struct InternNode {
  unsigned int hash;
  InternString value;
  InternNode *next;
};

typedef struct Intern {
  InternNode *ptr;
} Intern;

InternString *intern(Intern *intern, StringSlice string);

Intern Intern_new();

unsigned int Intern_len(Intern *intern);

#endif // INTERN_H