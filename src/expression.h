// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: expression.h
//
// Authors:
//          Matej Nunhardt (xnunham00)

#ifndef EXPRESSION_H
#define EXPRESSION_H

#include "ast.h"
#include "scanner.h"

Node *parse_expression(scanner_t *scanner, token_t *current, token_t *first);

#endif // EXPRESSION_H