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

// nedokoncene

#endif