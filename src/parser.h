// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: parser.h
//
// Authors:
//	Anton Kučík (xkucika00)

#include "ast.h"
#include "error.h"
#include "scanner.h"
#ifndef PARSER_H
#define PARSER_H

#include "scanner.h"

void parse_program(scanner_t *scanner, Node **root);

#endif