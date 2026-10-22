/*
 * Project: Implementation of a compiler for the imperative language IFJ26
 *
 * File: symtable.c
 *
 * Authors:
 *    Matej Nunhardt (xnunham00)
 */

#include "symtable.h"
#include "hashtable.h"
#include <stdlib.h>

struct Symtable {
  HashTable **scopes;
  size_t count;
  size_t capacity;
};

#define SCOPES_INITIAL_CAPACITY 8
#define SCOPES_INITIAL_HASHTABLE_CAPACITY 16

static void symbol_free(void *value) {
  Symbol *symbol = (Symbol *)value;
  if (symbol == NULL) {
    return;
  }

  if (symbol->kind == SYM_FUNCTION) {
    free(symbol->info.func.param_types);
  }
  free(symbol);
}

static Symbol *table_insert(HashTable *table, const char *name, Symbol sym) {
  if (hashtable_search(table, name) != NULL) {
    return NULL;
  }
  Symbol *new_sym = malloc(sizeof *new_sym);

  if (new_sym == NULL) {
    return NULL;
  }
  *new_sym = sym;

  if (hashtable_insert(table, name, new_sym) == false) {
    free(new_sym);
    return NULL;
  }
  return new_sym;
}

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
  HashTable *hashtable = hashtable_create(SCOPES_INITIAL_HASHTABLE_CAPACITY);
  if (hashtable == NULL) {
    return false;
  }

  st->scopes[st->count] = hashtable;
  st->count++;

  return true;
}

void symtable_scope_pop(Symtable *st) {
  if (st->count <= 1) {
    return;
  }

  st->count--;
  hashtable_destroy(st->scopes[st->count], symbol_free);
  st->scopes[st->count] = NULL;
}

void symtable_destroy(Symtable *st) {
  if (st == NULL) {
    return;
  }

  for (size_t i = 0; i < st->count; i++) {
    hashtable_destroy(st->scopes[i], symbol_free);
  }

  free(st->scopes);
  free(st);
}

Symbol *symtable_insert(Symtable *st, const char *name, Symbol sym) {
  return table_insert(st->scopes[st->count - 1], name, sym);
}

Symbol *symtable_insert_global(Symtable *st, const char *name, Symbol sym) {
  return table_insert(st->scopes[0], name, sym);
}

Symbol *symtable_lookup(Symtable *st, const char *name) {
  for (size_t i = st->count; i > 0; i--) {
    Symbol *found = hashtable_search(st->scopes[i - 1], name);
    if (found != NULL) {
      return found;
    }
  }
  return NULL;
}

Symbol *symtable_lookup_current(Symtable *st, const char *name) {
  return hashtable_search(st->scopes[st->count - 1], name);
}