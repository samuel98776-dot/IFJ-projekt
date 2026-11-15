// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: semantic.h
//
// Authors:
//	Anton Kučík (xkucika00)

#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"

/**
 *@brief Checks the semantics of the program and fills in types in the AST
 *@param root root of the tree  from the parser
 */

void semantic_analyze(Node *root);

/**
 * @brief Frees the memory of the semantic analysis, safe to call repeatedly
 */

void semantic_free(void);

#endif