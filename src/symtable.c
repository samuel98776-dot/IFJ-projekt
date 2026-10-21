/*
 * Project: Implementation of a compiler for the imperative language IFJ26
 *
 * File: symtable.c
 *
 * Authors:
 *    Matej Nunhardt (xnunham00)
 */

#include "symtable.h"
#include "hastable.h"
#include <stdlib.h>
#include <string.h>

struct Symtable {
  HashTable **scopes;
  size_t count;
  size_t capacity
};

#define SCOPES_INITIAL_CAPACITY 8
#define SCOPES_INITIAL_HASHTABLE_CAPACITY 16

Symtable *symtable_create(void) {
  Symtable *st = malloc(sizeof *st);
  if (st == NULL) {
    return NULL;
  }

  st->scopes = malloc(SCOPES_INITIAL_CAPACITY * sizeof *st->scopes);
  if (st->scopes == NULL) {
    free(st);
    return NULL;
  }
  st->count = 0;
  st->capacity = SCOPES_INITIAL_CAPACITY;

  if (symtable_scope_push(st) == false) {
    free(st->scopes);
    free(st);
    return NULL;
  }
  return st;
}

bool symtable_scope_push(Symtable *st) {
  if (st->count == st->capacity) {
    HashTable **new_scopes =
        realloc(st->scopes, st->capacity * 2 * sizeof *st->scopes);
    if (new_scopes == NULL) {
      return false;
    }

    st->scopes = new_scopes;
    st->capacity = st->capacity * 2;
  }
  HashTable *hashtable = hashtable_create(SCOPES_INITIAL_CAPACITY);
  if (hashtable == NULL) {
    return false;
  }

  st->scopes[st->count] = hashtable;
  st->count++ :

      return true;
}

void symbtable_scope_pop(Symtable *st) {
  if (st->count <= 1) {
    return;
  }

  st->count--;
  hashtable_destroy(st->scopes[st->count], NULL);
  st->scopes[st->count] = NULL:
}
// nedokoncene
