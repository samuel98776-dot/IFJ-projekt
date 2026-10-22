/*
 * Project: Implementation of a compiler for the imperative language IFJ26
 *
 * File: symtable.h
 *
 * Authors:
 *    Matej Nunhardt (xnunham00)
 */

#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>
#include <stddef.h>

// data types of language IFJ26
typedef enum {
  TYPE_INT,
  TYPE_DOUBLE,
  TYPE_STRING,
  TYPE_UNIT,
  TYPE_BOOL,
  TYPE_UNKNOWN,
  TYPE_ANY
} DataType;

typedef enum { SYM_VARIABLE, SYM_FUNCTION } SymbolKind;

typedef struct {
  DataType type;
  bool is_mutable;
} VarInfo;

typedef struct {
  DataType return_type;
  size_t param_count;
  DataType *param_types;
  bool is_defined;
  bool is_main;
} FuncInfo;

typedef struct {
  SymbolKind kind;
  union {
    VarInfo var;
    FuncInfo func;
  } info;
} Symbol;

typedef struct Symtable Symtable;

Symtable *symtable_create(void);

void symtable_destroy(Symtable *st);

bool symtable_scope_push(Symtable *st);

void symtable_scope_pop(Symtable *st);

Symbol *symtable_insert(Symtable *st, const char *name, Symbol sym);

Symbol *symtable_insert_global(Symtable *st, const char *name, Symbol sym);

Symbol *symtable_lookup(Symtable *st, const char *name);

Symbol *symtable_lookup_current(Symtable *st, const char *name);

#endif
