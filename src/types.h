// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: types.h
//
// Authors:
//   Matej Nunhardt (xnunham00)

#ifndef TYPES_H
#define TYPES_H

/**
 * @brief Data types of IFJ26, shared by the AST, symbol table, semantic
 *        analysis and code generator
 */
typedef enum {
  TYPE_INT,
  TYPE_DOUBLE,
  TYPE_STRING,
  TYPE_UNIT,
  TYPE_BOOL,
  TYPE_UNKNOWN, // not known yet: not written in the source, or before the
                // semantic analysis fills it in
  TYPE_ANY      // parameter of print/toStr that accepts any type, or result of
                // a block that always ends with return
} DataType;

#endif // TYPES_H