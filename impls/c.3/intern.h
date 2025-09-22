#include <stdint.h>

typedef struct InternString {
    uint32_t hash;
    char* key;
    size_t len;
    size_t ref_count;
} InternString;

typedef struct Intern {
    InternString** arr;
    size_t capacity;
    uint32_t seed;
} Intern;

Intern Intern_new();
Intern Intern_construct(const size_t len);

void Intern_free(Intern* intern);
void InternString_free(InternString** value);
InternString** InternString_clone(InternString** value);

InternString** intern(Intern* this, const char* key, const size_t keylen);