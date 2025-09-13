#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "intern.h"
#include "heap_string.h"
#include "config.h"

Intern Intern_new() {
  Intern intern = {NULL};
  return intern;
}

unsigned int Intern_len(Intern *intern) {
  InternNode *ptr = intern->ptr;
  int len = 0;
  while (ptr != NULL) {
    assert(len < MAX_LOOP_SIZE /* Max loop size exceeded */);
    len += 1;
    ptr = ptr->next;
  }
  return len;
}

InternNode *find(InternNode *node, unsigned int hash) {
  if (node == NULL) {
    return NULL;
  }

  if (hash == node->hash) {
    return node;
  } else if (node->next != NULL) {
    return find(node->next, hash);
  } else {
    return NULL;
  }
}

InternString InternString_new(String string) {
  InternString s = {string, 1};
  return s;
}

InternNode *Node_new(String string, unsigned int hash) {
  InternNode *node = malloc(sizeof(InternNode));
  node->hash = hash;
  node->next = NULL;
  node->value = InternString_new(string);
  return node;
}

InternNode *Node_push(InternNode **node, String string, unsigned int hash) {
  printf("push %p\n", node);
  if (*node == NULL) {
    printf("new_node\n");
    *node = Node_new(string, hash);
    return *node;
  } else {
    printf("next_push\n");
    return Node_push(&(*node)->next, string, hash);
  }
}

unsigned int calculate_hash(StringSlice string) {
  assert(string.len < MAX_LOOP_SIZE);

  unsigned int hash = 1;
  for (int i = 0; i < string.len; i++) {
    char *ch = string.ptr + i * sizeof(char);
    hash *= *ch;
  }
  printf("hash: %d\n", hash);
  return hash;
}

InternString *intern(Intern *intern, StringSlice string) {
  printf("intern: find\n");
  unsigned int hash = calculate_hash(string);
  InternNode *node = find(intern->ptr, hash);
  if (node == NULL) {
    printf("null: String_new\n");
    String s = String_new(string.len);
    printf("String_push_str\n");
    String_push_slice(&s, string);
    printf("Node_push\n");
    InternNode *node = Node_push(&intern->ptr, s, hash);
    return &node->value;
  } else {
    printf("some: ref_count += 1\n");
    node->value.ref_count += 1;
    return &node->value;
  }
}