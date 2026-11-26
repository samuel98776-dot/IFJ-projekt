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

/** @brief Kind of a symbol */
typedef enum {
  SYM_VARIABLE, // variable or parameter
  SYM_FUNCTION  // function, its record is in func
} SymbolKind;

/**
 * @brief Symbol stored in the symbol table, a variable or a function
 *
 * The name of the symbol is not stored here, it is the key in the table.
 */
typedef struct {
  SymbolKind kind;
  DataType type;     // type of the variable, not used for functions
  bool is_mutable;   // true for var, false for val
  char *unique_name; // unique name of the variable for the code generator,
                     // points into the AST, the symbol table does not free it
  void *func;        // record of the function (SYM_FUNCTION), owned by the
                     // caller, the symbol table does not free it
} Symbol;

/**
 * @brief Symbol table, a stack of scopes, each scope is one hash table
 *
 * The bottom scope (index 0) is never closed. The structure is opaque, its
 * fields are defined in symtable.c.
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
 * @param sym Symbol to insert, copied into the table
 * @return Pointer to the stored symbol, or NULL if the name already exists
 *         in the current scope
 */
Symbol *symtable_insert(Symtable *st, const char *name, Symbol sym);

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