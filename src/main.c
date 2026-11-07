// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: parser.c
//
// Authors:
//	Anton Kučík (xkucika00)
//
//
//

#include "ast.h"
#include "error.h"
#include "parser.h"
#include "scanner.h"

#include <stdio.h>

static scanner_t *scanner = NULL;
static Node *root = NULL;

static void cleanup(void) {
  ast_free(root);
  root = NULL;
  scanner_destroy(scanner);
  scanner = NULL;
}

int main(void) {

  scanner = scanner_create(stdin);
  error_register_cleanup(cleanup);
  parse_program(scanner, &root);
  _cleanup();
  return 0;
}