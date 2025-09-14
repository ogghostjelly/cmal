#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include "intern.h"
#include "assert.h"
#include "config.h"
#include "murmur3.h"

Intern intern_construct(const size_t len) {
  Intern intern;
  intern.arr = malloc(len * sizeof(InternString *));
  for (int i = 0; i < len; i++) {
    intern.arr[i] = NULL;
  }
  intern.capacity = len;

  // Generate a seed from `rand()` and
  // randomize it more by passing it to murmur hash
  // TODO: rand() is not secure, use a better random function
  int r = rand();
  intern.seed = murmur3_64((char *)(&r), 4, intern.seed);

  return intern;
}

Intern intern_new() { return intern_construct(16); }

bool slicecmp(char *cstr, char *slice, const size_t slicelen) {
  printf("slicecmp\n");
  assert(slicelen < MAX_LOOP_SIZE);

  for (int i = 0; i < slicelen; i++) {
    if (*cstr != *slice) {
      return false;
    }
    cstr += sizeof(char);
    slice += sizeof(char);
  }

  return *cstr == '\0';
}

uint32_t hash_key(Intern *this, char *key, const size_t len) {
  return murmur3_64(key, len, this->seed) % this->capacity;
}

InternString **get(Intern *this, uint32_t hash, char *key,
                   const size_t keylen) {
  printf("get: hash: %d, key: %s, len: %d\n", hash, key, keylen);

  for (int i = 0; i < this->capacity; i++) {
    size_t index = (hash + i) % this->capacity;
    InternString **bucket_ptr = &this->arr[index];
    InternString *bucket = *bucket_ptr;
    printf("bucket: %p\n", bucket);
    if (bucket == NULL || slicecmp(bucket->key, key, keylen)) {
      return bucket_ptr; // Bucket found!
    } else if (bucket->hash != hash) {
      break; // No space left!
    }
  }

  return NULL;
}

void reallocate(Intern *this, const size_t new_len);

/// Find an unoccupied bucket or reallocate until there is one.
InternString **get_or_reallocate(Intern *this, uint32_t hash, char *key,
                                 const size_t keylen) {
  assert(hash_key(this, key, keylen) == hash);
  InternString **bucket_ptr;

  int i = 0;
  while (true) {
    assert(i++ < MAX_LOOP_SIZE);
    printf("finding bucket...\n");
    bucket_ptr = get(this, hash, key, keylen);
    if (bucket_ptr != NULL) {
      break;
    }
    printf("no space reallocating...\n");
    reallocate(this, this->capacity * 2);
  }

  assert(bucket_ptr != NULL);
  return bucket_ptr;
}

void reallocate(Intern *this, const size_t new_len) {
  assert(this->capacity < MAX_LOOP_SIZE);

  printf("reallocate: intern_construct %d\n", new_len);
  Intern new_intern = intern_construct(new_len);

  for (int i = 0; i < this->capacity; i++) {
    InternString *bucket = this->arr[i];
    if (bucket == NULL) {
      continue;
    }

    int hash = hash_key(&new_intern, bucket->key, bucket->len);
    InternString **new_bucket =
        get_or_reallocate(&new_intern, hash, bucket->key, bucket->len);
    *new_bucket = bucket;
  }

  *this = new_intern;
}

void debug_print(Intern *this) {
  printf("{");
  bool draw_separator = false;
  for (int i = 0; i < this->capacity; i++) {
    if (this->arr[i] == NULL) {
      continue;
    }

    if (draw_separator) {
      printf(", ");
    } else {
      draw_separator = true;
    }

    if (this->arr[i] != NULL) {
      printf("%s", this->arr[i]->key);
    }
  }
  printf("}\n");
  /*for (int i = 0; i < this->len; i++) {
    if (this->arr[i] != NULL) {
      printf("buck (%d): %d\n", i, this->arr[i]->hash);
    } else {
      printf("buck (%d): %p\n", i, this->arr[i]);
    }
  }*/
}

InternString *intern(Intern *this, char *key, const size_t keylen) {
  printf("intern: %s\n", key);
  uint32_t hash = hash_key(this, key, keylen);
  printf("hashed: %d\n", hash);
  InternString **bucket_ptr = get_or_reallocate(this, hash, key, keylen);
  printf("get/realloc\n");

  if (*bucket_ptr == NULL) {
    printf("filling bucket\n");
    // If the bucket is empty, then allocate one with the given string.
    *bucket_ptr = malloc(sizeof(InternString));
    InternString *bucket = *bucket_ptr;
    bucket->hash = hash;

    bucket->key = malloc(sizeof(char) * keylen + 1);
    memcpy(bucket->key, key, keylen);
    char *end = bucket->key + sizeof(char) * keylen;
    *end = '\0';
    printf("filled:%s\n", bucket->key);

    bucket->len = keylen;
    bucket->ref_count = 1;
    debug_print(this);
    return bucket;
  } else {
    printf("returning bucket\n");
    // If the bucket is not empty,
    // then just return the existing interned string.
    InternString *bucket = *bucket_ptr;
    bucket->ref_count += 1;
    debug_print(this);
    return bucket;
  }
}
