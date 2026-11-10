// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: semantic.h
//
// Authors:
//	Anton Kučík (xkucika00)

#include "semantic.h"
#include "error.h"
#include "hashtable.h"
#include <stdlib.h>
#include <string.h>

typedef enum { FUNC_UNCHECKED, FUNC_IN_PROGRESS, FUNC_DONE } FuncState;

typedef struct {
  Param *params;
  size_t param_count;
  DataType return_type;
  Node *def;
  FuncState state;
} FuncSymbol;

static Htable *functions = NULL;
static FuncSymbol *user_funcs = NULL;

void semantic_free(void) {
  hashtable_destroy(functions);
  functions = NULL;
  free(user_funcs);
  user_funcs = NULL;
}

/**
 * @brief Puts all functions of the program into the function table
 *
 * Fails with error 4 if two functions have the same name or if one function
 * has two parameters with the same name.
 *
 * @param root root of the program tree
 */

static void register_functions(Node *root) {
  size_t count = root->data.program.functions.count;
  user_funcs = error_malloc(count * sizeof(FuncSymbol));

  for (size_t index = 0; index < count; index++) {
    Node *f = root->data.program.functions.items[index];
    user_funcs[index].params = f->data.func_def.params;
    user_funcs[index].param_count = f->data.func_def.param_count;
    user_funcs[index].return_type = f->data.func_def.return_type;
    user_funcs[index].def = f;
    user_funcs[index].state = FUNC_UNCHECKED;
    HT_Insert_Return_Values result =
        hashtable_insert(functions, f->data.func_def.name, &user_funcs[index]);
    if (result == HT_KEY_ALREADY_EXISTS) {
      error_exit(ERR_SEM_REDEFINITION, (int)f->line,
                 "funkcia '%s' je uz definovana", f->data.func_def.name);
    }
    if (result == HT_ALLOCATION_FAILURE) {
      error_exit(ERR_INTERNAL, LINE_UNKNOWN,
                 "nepodarilo sa vlozit funkciu do tabulky");
    }
    Param *params = f->data.func_def.params;
    size_t param_count = f->data.func_def.param_count;
    for (size_t idx_ = 0; idx_ < param_count; idx_++) {
      for (size_t idx_in = idx_ + 1; idx_in < param_count; idx_in++) {
        if (strcmp(params[idx_].name, params[idx_in].name) == 0) {
          error_exit(ERR_SEM_REDEFINITION, (int)f->line,
                     "parameter '%s' je definovany dvakrat", params[idx_].name);
        }
      }
    }
  }
}

/**
 * @brief Checks the @main function: exactly one, no parameters, returns Unit
 * @param root root of the program tree
 */

static void check_main(Node *root) {
  size_t count = root->data.program.functions.count;
  int main_count = 0;
  Node *main_function = NULL;
  for (size_t index = 0; index < count; index++) {
    Node *f = root->data.program.functions.items[index];
    if (f->data.func_def.is_main) {
      main_count++;
      main_function = f;
    }
  }
  if (main_count == 0) {
    error_exit(ERR_SEM_UNDEFINED, LINE_UNKNOWN, "chyba funkcia @main");
  } else if (main_count > 1) {
    error_exit(ERR_SEM_REDEFINITION, (int)main_function->line,
               "@main je viac krat");
  } else if (main_function->data.func_def.param_count != 0) {
    error_exit(ERR_SEM_ARGUMENTS, (int)main_function->line,
               "@main moze mat len jeden argument a to unit");
  } else if (main_function->data.func_def.return_type != TYPE_UNIT &&
             main_function->data.func_def.return_type != TYPE_UNKNOWN) {
    error_exit(ERR_SEM_TYPE, (int)main_function->line,
               "funkcia @main musi vracat UNIT");
  }
}
void semantic_analyze(Node *root) {
  functions = hashtable_create();
  if (functions == NULL) {
    error_exit(ERR_INTERNAL, LINE_UNKNOWN, "internal error");
  }
  register_functions(root);
  check_main(root);
  semantic_free();
}
