// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: symtable.c
//
// Authors:
//   Matej Nunhardt (xnunham00)

#include "symtable.h"
#include "error.h"
#include "hashtable.h"
#include <stdlib.h>

#define SCOPES_INITIAL_CAPACITY 8

struct Symtable {
  Htable **scopes; // stack of scopes, scopes[0] is the global scope
  size_t count;    // number of open scopes, scopes[count - 1] is the current
  size_t capacity; // number of allocated places in scopes
};

/**
 * @brief Frees one symbol, used as the free_value callback of the hash table
 * @param value Pointer to the symbol, NULL is allowed
 */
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

/**
 * @brief Inserts a symbol into the given scope, common part of both inserts
 * @param table Hash table of the scope
 * @param name Name of the symbol
 * @param sym Symbol to insert
 * @return Pointer to the stored symbol, or NULL if the name already exists
 */
static Symbol *table_insert(Htable *table, const char *name, Symbol sym) {
  // the table stores a pointer, so the symbol is copied to the heap
  Symbol *new_sym = error_malloc(sizeof *new_sym);
  *new_sym = sym;

  // insert fails only if the name already exists
  if (hashtable_insert(table, name, new_sym) != HT_INSERTED) {
    free(new_sym);
    return NULL;
  }
  return new_sym;
}

Symtable *symtable_create(void) {
  Symtable *st = error_malloc(sizeof *st);
  st->scopes = error_malloc(SCOPES_INITIAL_CAPACITY * sizeof *st->scopes);
  st->count = 0;
  st->capacity = SCOPES_INITIAL_CAPACITY;

  // the global scope, it stays open until symtable_destroy
  symtable_scope_push(st);
  return st;
}

void symtable_scope_push(Symtable *st) {
  // the stack of scopes is full, double its capacity
  if (st->count == st->capacity) {
    Htable **new_scopes =
        error_realloc(st->scopes, st->capacity * 2 * sizeof *st->scopes);

    st->scopes = new_scopes;
    st->capacity = st->capacity * 2;
  }

  // the hash table uses plain malloc, so its failure is checked here
  Htable *hashtable = hashtable_create();
  if (hashtable == NULL) {
    error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
  }

  st->scopes[st->count] = hashtable;
  st->count++;
}

void symtable_scope_pop(Symtable *st) {
  // never close the global scope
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
  // from the current scope down to the global one, so an inner symbol shadows
  // an outer symbol with the same name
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