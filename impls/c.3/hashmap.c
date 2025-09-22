#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include <assert.h>
#include <string.h>
#include "hashmap.h"
#include "murmur3.h"

HashMap HashMap_new(size_t log2_capacity) {
    HashMap map;
    map.log2_capacity = log2_capacity;
    map.capacity = 1 << log2_capacity;
    map.arr = malloc(sizeof(Bucket*) * map.capacity);
    for (int i = 0; i < map.capacity; i++) {
        map.arr[i] = NULL;
    }
    // Generate a seed from `rand()` and
    // randomize it more by passing it to murmur hash
    // TODO: rand() is not secure, use a better random function
    int k = rand();
    map.seed = murmur3((const char*) &k, 4, rand());
    return map;
}

void HashMap_free(HashMap* value) {
    for (int i = 0; i < value->capacity; i++) {
        Bucket* bucket = value->arr[i];
        if (bucket == NULL) {
            continue;
        }

        MalVal_free(&bucket->key);
        MalVal_free(&bucket->value);
        free(bucket);
    }
    free(value->arr);
}

bool HashMap_compare_key(const MalVal* a, const MalVal* b) {
    if (a->tag != b->tag) {
        return false;
    }

    switch (a->tag) {
    case string:
        return (strcmp(String_c_str(&a->data.string),
                       String_c_str(&b->data.string))) == 0;
    case symbol:
        return (strcmp((*a->data.symbol)->key, (*b->data.symbol)->key)) == 0;
    case keyword:
        return (strcmp((*a->data.keyword)->key, (*b->data.keyword)->key)) == 0;
    case boolean:
        return a->data.boolean == b->data.boolean;
    case integer:
        return a->data.integer == b->data.integer;
    case nil:
        return true;
    default:
        fprintf(stderr,
                "cannot compare in hashmap: %s and %s\n",
                mal_type_name(a->tag),
                mal_type_name(b->tag));
        assert(0 && "cannot compare in hashmap");
    }
}

uint32_t HashMap_murmur3_value(const MalVal* value, uint32_t seed) {
    switch (value->tag) {
    case string:
        String* string = &value->data.string;
        return murmur3(string->ptr, string->len, seed) + value->tag;
    case symbol:
        InternString* symbol = *value->data.symbol;
        return murmur3(symbol->key, symbol->len, seed) + value->tag;
    case keyword:
        InternString* keyword = *value->data.keyword;
        return murmur3(keyword->key, keyword->len, seed) + value->tag;
    case boolean:
        bool* boolean = &value->data.boolean;
        return murmur3((const char*) boolean, 1, seed) + value->tag;
    case integer:
        long* integer = &value->data.integer;
        return murmur3((const char*) integer, sizeof(*integer), seed) +
               value->tag;
    case nil:
        return nil;
    default:
        fprintf(stderr, "cannot hash tag: %s\n", mal_type_name(value->tag));
        assert(0 && "cannot hash tag");
    }
}

uint32_t HashMap_hash_key(HashMap* this, const MalVal* value) {
    uint32_t hash = HashMap_murmur3_value(value, this->seed);
    return (hash * 2654442313u) >> (64 - this->log2_capacity);
}

Bucket** HashMap_get_buck(HashMap* this, const MalVal* key) {
    assert(this->capacity < MAX_LOOP_SIZE);
    uint32_t hash = HashMap_hash_key(this, key);

    for (int i = 0; this->capacity; i++) {
        size_t index = (hash + (i * i)) % this->capacity;
        Bucket** bucket_ptr = &this->arr[index];
        Bucket* bucket = *bucket_ptr;
        if (bucket == NULL) {
            return bucket_ptr;
        }

        if (bucket->hash != hash) {
            break;
        } else if (HashMap_compare_key(&bucket->key, key)) {
            return bucket_ptr;
        }
    }

    return NULL;
}

void HashMap_resize(HashMap* this, size_t new_log2_capacity);

Bucket** HashMap_get_or_realloc(HashMap* this, const MalVal* key) {
    int i = 0;
    while (true) {
        assert(i++ < MAX_LOOP_SIZE);
        Bucket** bucket_ptr = HashMap_get_buck(this, key);
        if (bucket_ptr != NULL) {
            return bucket_ptr;
        }
        HashMap_resize(this, this->log2_capacity + 1);
    }
}

void HashMap_resize(HashMap* this, size_t new_log2_capacity) {
    printf("resize\n");
    HashMap new_map = HashMap_new(new_log2_capacity);

    for (int i = 0; i < this->capacity; i++) {
        Bucket** bucket_ptr = &this->arr[i];
        Bucket* bucket = *bucket_ptr;
        if (bucket == NULL) {
            continue;
        }

        Bucket** new_bucket_ptr =
            HashMap_get_or_realloc(&new_map, &bucket->key);
        *new_bucket_ptr = bucket;
    }

    free(this->arr);
    *this = new_map;
}

MalVal* HashMap_get(HashMap* this, const MalVal* key) {
    Bucket** bucket_ptr = HashMap_get_or_realloc(this, key);
    Bucket* bucket = (*bucket_ptr);
    if (bucket == NULL) {
        return NULL;
    } else {
        return &bucket->value;
    }
}

/*void debug_print(HashMap* this) {
    for (int i = 0; i < this->capacity; i++) {
        printf("buck (%u): ", i);
        Bucket* bucket = this->arr[i];
        if (bucket != NULL) {
            printf("%u: ", bucket->hash);
            printf("(");
            mal_fprintf(stdout, &bucket->key);
            printf(" ");
            mal_fprintf(stdout, &bucket->value);
            printf(")");
        } else {
            printf("%p", bucket);
        }
        printf("\n");
    }
}*/

void HashMap_insert(HashMap* this, MalVal key, MalVal value) {
    // printf("hash: %d\n", HashMap_hash_key(this, &key));

    Bucket** bucket_ptr = HashMap_get_or_realloc(this, &key);
    if (*bucket_ptr == NULL) {
        *bucket_ptr = malloc(sizeof(Bucket));
    }

    (*bucket_ptr)->hash = HashMap_hash_key(this, &key);
    (*bucket_ptr)->key = key;
    (*bucket_ptr)->value = value;

    // debug_print(this);
}