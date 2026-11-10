// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: parser.h
//
// Authors:
//	Anton Kučík (xkucika00)

#ifndef PARSER_H
#define PARSER_H

#include "ast.h"
#include "scanner.h"

/**
 * @brief Parses the program by recursive descent and builds the AST
 * @param scanner scanner to read tokens from
 * @param root    output: root of the tree, set right at the start
 */
void parse_program(scanner_t *scanner, Node **root);

#endif // PARSER_H