// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: codegen.h
//
// Authors:
//   Jakub Jastrabík (xjastrj00)
//   Matej Nunhardt  (xnunham00)


#ifndef CODEGEN_H
#define CODEGEN_H

#include "ast.h"

/** // TODO dokoncit komentar ->
 * @brief Generates IFJcode26 code of the whole program
 * 
 * Expressions are evaluated on the data stack of the interpeeter
 * Arguments of a function call are passed on the data stack and the function 
 * leaves its return value there.
 * 
 * @param node Root of the AST (NODE_PROGRAM) after the semantic analysis
 * Types of the nodes must be filled in 
 * @note The code is written to the standard output
 */

 void generate_code(Node *node);

 #endif // CODEGEN_H