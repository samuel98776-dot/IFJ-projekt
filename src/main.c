// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: main.c
//
// Authors:
//	Anton Kučík (xkucika00)
//
//
//

#include "ast.h"
#include "codegen.h"
#include "error.h"
#include "parser.h"
#include "scanner.h"
#include "semantic.h"


#include <stdio.h>

static scanner_t *scanner = NULL;
static Node *root = NULL;

static void cleanup(void) {
  semantic_free();
  ast_free(root);
  root = NULL;
  scanner_destroy(scanner);
  scanner = NULL;
}

int main(void) {

  scanner = scanner_create(stdin);
  error_register_cleanup(cleanup);
  parse_program(scanner, &root);
  semantic_analyze(root);
  generate_code(root);
  error_register_cleanup(NULL);
  cleanup();
  return ERR_NONE;
}