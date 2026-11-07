// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: expression.c
//
// Authors:
//          Matej Nunhardt (xnunham00)

#include "expression.h"
#include "error.h"
#include "stack.h"
#include <stdlib.h>

typedef enum {
  PSA_MUL,
  PSA_ADD,
  PSA_REL,
  PSA_EQ,
  PSA_AND,
  PSA_OR,
  PSA_UNARY,
  PSA_LPAR,
  PSA_RPAR,
  PSA_ID,
  PSA_END,
  PSA_COUNT
} PsaSymbol;