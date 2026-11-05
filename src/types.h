// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: types.h
//
// Authors:
//	Matej Nunhardt (xnunham00)

#ifndef TYPES_H
#define TYPES_H

typedef enum {
  TYPE_INT,
  TYPE_DOUBLE,
  TYPE_STRING,
  TYPE_UNIT,
  TYPE_BOOL,
  TYPE_UNKNOWN, // funcition return type
  TYPE_ANY      // any type
} DataType;

#endif // TYPES_H