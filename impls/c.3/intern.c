#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include "intern.h"
#include "assert.h"
#include "config.h"
#include "murmur3.h"

Intern Intern_construct(const size_t len) {
    Intern intern;
    intern.arr = malloc(len * sizeof(InternString*));
    for (int i = 0; i < len; i++) {
        intern.arr[i] = NULL;
    }
    intern.capacity = len;

    // Generate a seed from `rand()` and
    // randomize it more by passing it to murmur hash
    // TODO: rand() is not secure, use a better random function
    int k = rand();
    intern.seed = murmur3((const char*) &k, 4, rand());

    return intern;
}

Intern Intern_new() {
    return Intern_construct(16);
}

void Intern_free(Intern* intern) {
    for (int i = 0; i < intern->capacity; i++) {
        free(intern->arr[i]);
    }
    free(intern->arr);
}

InternString** InternString_clone(InternString** value) {
    (*value)->ref_count += 1;
    return value;
}

bool slicecmp(const char* cstr, const char* slice, const size_t slicelen) {
    assert(slicelen < MAX_LOOP_SIZE);

    for (int i = 0; i < slicelen; i++) {
        if (cstr[i] != slice[i]) {
            return false;
        } else if (cstr[i] == '\0') {
            return false;
        }
    }

    return cstr[slicelen] == '\0';
}

uint32_t hash_key(Intern* this, const char* key, const size_t len) {
    return murmur3(key, len, this->seed) % this->capacity;
}

InternString**
get(Intern* this, uint32_t hash, const char* key, const size_t keylen) {
    for (int i = 0; i < this->capacity; i++) {
        size_t index = (hash + i) % this->capacity;
        InternString** bucket_ptr = &this->arr[index];
        InternString* bucket = *bucket_ptr;
        if (bucket == NULL || slicecmp(bucket->key, key, keylen)) {
            return bucket_ptr; // Bucket found!
        } else if (bucket->hash != hash) {
            break; // No space left!
        }
    }

    return NULL;
}

void reallocate(Intern* this, const size_t new_len);

/// Find an unoccupied bucket or reallocate until there is one.
InternString** get_or_reallocate(Intern* this,
                                 uint32_t hash,
                                 const char* key,
                                 const size_t keylen) {
    assert(hash_key(this, key, keylen) == hash);
    InternString** bucket_ptr;

    int i = 0;
    while (true) {
        assert(i++ < MAX_LOOP_SIZE);
        bucket_ptr = get(this, hash, key, keylen);
        if (bucket_ptr != NULL) {
            break;
        }
        reallocate(this, this->capacity * 2);
    }

    assert(bucket_ptr != NULL);
    return bucket_ptr;
}

void reallocate(Intern* this, const size_t new_len) {
    assert(this->capacity < MAX_LOOP_SIZE);

    Intern new_intern = Intern_construct(new_len);

    for (int i = 0; i < this->capacity; i++) {
        InternString* bucket = this->arr[i];
        if (bucket == NULL) {
            continue;
        }

        int hash = hash_key(&new_intern, bucket->key, bucket->len);
        InternString** new_bucket =
            get_or_reallocate(&new_intern, hash, bucket->key, bucket->len);
        *new_bucket = bucket;
    }

    *this = new_intern;
}

InternString** intern(Intern* this, const char* key, const size_t keylen) {
    uint32_t hash = hash_key(this, key, keylen);
    InternString** bucket_ptr = get_or_reallocate(this, hash, key, keylen);

    if (*bucket_ptr == NULL) {
        // If the bucket is empty, then allocate one with the given
        // string.
        *bucket_ptr = malloc(sizeof(InternString));
        InternString* bucket = *bucket_ptr;
        bucket->hash = hash;

        bucket->key = malloc(sizeof(char) * keylen + 1);
        memcpy(bucket->key, key, keylen);
        bucket->key[keylen] = '\0';

        bucket->len = keylen;
        bucket->ref_count = 1;
        return bucket_ptr;
    } else {
        // If the bucket is not empty,
        // then just return the existing interned string.
        InternString* bucket = *bucket_ptr;
        bucket->ref_count += 1;
        return bucket_ptr;
    }
}

void InternString_free(InternString** value) {
    (*value)->ref_count -= 1;
    if ((*value)->ref_count == 0) {
        free((*value)->key);
        free(*value);
        *value = NULL;
    }
}