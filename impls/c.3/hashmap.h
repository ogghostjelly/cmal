#ifndef HASHMAP_H
#define HASHMAP_H

#include "types.h"

typedef struct Bucket {
    uint32_t hash;
    MalVal key;
    MalVal value;
} Bucket;

typedef struct HashMap {
    Bucket** arr;
    size_t log2_capacity;
    size_t capacity;
    uint32_t seed;
} HashMap;

HashMap HashMap_new(size_t log2_capacity);
void HashMap_free(HashMap* value);

void HashMap_insert(HashMap* this, MalVal key, MalVal value);
MalVal* HashMap_get(HashMap* this, const MalVal* key);

#endif // HASHMAP_H