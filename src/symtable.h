// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: symtable.h
//
// Authors:
//   Matej Nunhardt (xnunham00)

#ifndef SYMTABLE_H
#define SYMTABLE_H

#include "types.h"
#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Kind of a symbol, decides which member of Symbol.info is valid
 */
typedef enum { SYM_VARIABLE, SYM_FUNCTION } SymbolKind;

/**
 * @brief Information about a variable
 */
typedef struct {
  DataType type;
  bool is_mutable;   // true for var, false for val
  char *unique_name; // unique name of the variable for code generator
                     // point into AST, the symbol table does not free it 
} VarInfo;

/**
 * @brief Information about a function
 */
typedef struct {
  DataType return_type;
  size_t param_count;
  DataType *param_types; // array of param_count types, allocated with malloc
  bool is_defined;       // false if the function was only used, not defined yet
  bool is_main;
} FuncInfo;

/**
 * @brief Symbol stored in the symbol table
 *
 * The name of the symbol is not stored here, it is the key in the table.
 */
typedef struct {
  SymbolKind kind;
  union {
    VarInfo var;
    FuncInfo func;
  } info;
} Symbol;

/**
 * @brief Symbol table, a stack of scopes, each scope is one hash table
 *
 * The bottom scope (index 0) is the global scope with functions.
 */
typedef struct Symtable Symtable;

// All functions below end the program with error 99 if an allocation fails.

/**
 * @brief Creates a symbol table with one empty global scope
 * @return New symbol table, never NULL
 */
Symtable *symtable_create(void);

/**
 * @brief Frees the symbol table with all its scopes and symbols
 * @param st Symbol table, NULL is allowed
 */
void symtable_destroy(Symtable *st);

/**
 * @brief Opens a new empty scope
 * @param st Symbol table
 */
void symtable_scope_push(Symtable *st);

/**
 * @brief Closes the current scope and frees all its symbols
 * @param st Symbol table
 * @note The global scope is never closed, the call does nothing then
 */
void symtable_scope_pop(Symtable *st);

/**
 * @brief Inserts a symbol into the current scope
 * @param st Symbol table
 * @param name Name of the symbol, copied into the table
 * @param sym Symbol to insert, the table takes ownership of param_types
 * @return Pointer to the stored symbol, or NULL if the name already exists in
 * the current scope (then param_types is not freed, the caller must free it)
 */
Symbol *symtable_insert(Symtable *st, const char *name, Symbol sym);

/**
 * @brief Inserts a symbol into the global scope, no matter which scope is open
 * @param st Symbol table
 * @param name Name of the symbol, copied into the table
 * @param sym Symbol to insert, the table takes ownership of param_types
 * @return Pointer to the stored symbol, or NULL if the name already exists in
 * the global scope (then param_types is not freed, caller must free it)
 */
Symbol *symtable_insert_global(Symtable *st, const char *name, Symbol sym);

/**
 * @brief Finds a symbol, searches from the current scope to the global one
 * @param st Symbol table
 * @param name Name of the symbol
 * @return Symbol from the innermost scope that contains it, or NULL
 */
Symbol *symtable_lookup(Symtable *st, const char *name);

/**
 * @brief Finds a symbol only in the current scope
 * @param st Symbol table
 * @param name Name of the symbol
 * @return Found symbol, or NULL
 */
Symbol *symtable_lookup_current(Symtable *st, const char *name);

#endif // SYMTABLE_H