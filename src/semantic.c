// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: semantic.c
//
// Authors:
//	Anton Kučík (xkucika00)

#include "semantic.h"
#include "error.h"
#include "hashtable.h"
#include "symtable.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

/** @brief State of checking a function body */
typedef enum {
  FUNC_UNCHECKED,   /**< body not checked yet */
  FUNC_IN_PROGRESS, /**< body is being checked right now */
  FUNC_DONE         /**< body checked, return type known */
} FuncState;

/** @brief Record of a function in the function table */
typedef struct {
  Param *params;        /**< parameters of the function */
  size_t param_count;   /**< number of parameters */
  DataType return_type; /**< return type, TYPE_UNKNOWN until inferred */
  Node *def;            /**< definition in the AST, NULL for built-ins */
  FuncState state;      /**< state of checking the body */
} FuncSymbol;

static void check_function(FuncSymbol *fs);
static void check_block(Node *block);
static void check_statement(Node *stmt);
static DataType check_expression(Node *expr) {
  (void)expr;
  return TYPE_UNKNOWN;
}

/* Parameters of the built-in functions. */

static Param p_any[] = {{"value", TYPE_ANY}};
static Param p_double[] = {{"value", TYPE_DOUBLE}};
static Param p_string[] = {{"value", TYPE_STRING}};
static Param p_substr[] = {
    {"value", TYPE_STRING}, {"start", TYPE_INT}, {"end", TYPE_INT}};
static Param p_ord[] = {{"value", TYPE_STRING}, {"index", TYPE_INT}};
static Param p_int[] = {{"code", TYPE_INT}};

/** Table of all functions: name -> FuncSymbol. */
static Htable *functions = NULL;

/** Records of the functions defined in the program. */
static FuncSymbol *user_funcs = NULL;

/** Stack of scopes with local variables of the checked function. */
static Symtable *scopes = NULL;

/** Function whose body is being checked right now. */
static FuncSymbol *current_func = NULL;

static FuncSymbol builtins[] = {
    {p_any, 1, TYPE_UNIT, NULL, FUNC_DONE},      // print
    {NULL, 0, TYPE_STRING, NULL, FUNC_DONE},     // readLine
    {NULL, 0, TYPE_INT, NULL, FUNC_DONE},        // readInt
    {NULL, 0, TYPE_DOUBLE, NULL, FUNC_DONE},     // readDouble
    {p_any, 1, TYPE_STRING, NULL, FUNC_DONE},    // toStr
    {p_double, 1, TYPE_INT, NULL, FUNC_DONE},    // toInt
    {p_string, 1, TYPE_INT, NULL, FUNC_DONE},    // strLength
    {p_substr, 3, TYPE_STRING, NULL, FUNC_DONE}, // subStr
    {p_ord, 2, TYPE_INT, NULL, FUNC_DONE},       // ord
    {p_int, 1, TYPE_STRING, NULL, FUNC_DONE},    // chr
};

static const char *builtins_names[] = {
    "print", "readLine",  "readInt", "readDouble", "toStr",
    "toInt", "strLength", "subStr",  "ord",        "chr"};

/** @brief Puts the built-in functions into the function table */

static void add_builtins(void) {
  size_t count = sizeof(builtins) / sizeof(builtins[0]);
  for (size_t idx = 0; idx < count; idx++) {
    HT_Insert_Return_Values result =
        hashtable_insert(functions, builtins_names[idx], &builtins[idx]);
    if (result == HT_ALLOCATION_FAILURE) {
      error_exit(ERR_INTERNAL, LINE_UNKNOWN,
                 "nepodarilo sa vlozit funkciu do tabulky");
    }
  }
}

void semantic_free(void) {
  symtable_destroy(scopes);
  scopes = NULL;
  hashtable_destroy(functions, NULL);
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
               "@main nesmie mat parametre");
  } else if (main_function->data.func_def.return_type != TYPE_UNIT &&
             main_function->data.func_def.return_type != TYPE_UNKNOWN) {
    error_exit(ERR_SEM_TYPE, (int)main_function->line,
               "funkcia @main musi vracat UNIT");
  }
}

void semantic_analyze(Node *root) {
  functions = hashtable_create();
  if (functions == NULL) {
    error_exit(ERR_INTERNAL, LINE_UNKNOWN,
               "nepodarilo sa vytvorit tabulku funkcii");
  }
  add_builtins();
  register_functions(root);
  check_main(root);
  scopes = symtable_create();
  for (size_t i = 0; i < root->data.program.functions.count; i++) {
    check_function(&user_funcs[i]);
  }
  semantic_free();
}

static bool type_compatible(DataType target, DataType value) {
  if (target == value || (target == TYPE_DOUBLE && value == TYPE_INT)) {
    return true;
  }
  return false;
}

/**
 * @brief Checks the body of one function
 *
 * Parameters go into a new scope and cannot be changed. The body can be
 * a block or one expression. Skips functions that are already checked.
 *
 * @param fs function to check
 */

static void check_function(FuncSymbol *fs) {
  if (fs->state == FUNC_DONE) {
    return;
  }
  fs->state = FUNC_IN_PROGRESS;
  current_func = fs;
  symtable_scope_push(scopes);
  for (size_t index = 0; index < fs->param_count; index++) {
    Symbol sym;
    sym.kind = SYM_VARIABLE;
    sym.info.var.type = fs->params[index].type;
    sym.info.var.is_mutable = false;
    symtable_insert(scopes, fs->params[index].name, sym);
  }
  Node *body = fs->def->data.func_def.body;
  if (body->kind == NODE_BLOCK) {
    check_block(body);
  } else {
    check_expression(body);
  }
  symtable_scope_pop(scopes);
  fs->state = FUNC_DONE;
}

/**
 * @brief Checks all statements of a block in its own scope
 * @param block block node
 */

static void check_block(Node *block) {
  symtable_scope_push(scopes);
  for (size_t index = 0; index < block->data.block.statements.count; index++) {
    check_statement(block->data.block.statements.items[index]);
  }
  symtable_scope_pop(scopes);
}

/**
 * @brief Checks one statement of a block
 * @param statement statement node
 */

static void check_statement(Node *statement) {
  switch (statement->kind) {

  case NODE_VAR_DEF: {
    DataType type = check_expression(statement->data.var_def.init);
    DataType declared_type = statement->data.var_def.declared_type;
    if (declared_type == TYPE_UNKNOWN) {
      if (type == TYPE_UNKNOWN) {
        error_exit(ERR_SEM_TYPE, (int)statement->line,
                   "typ premennej '%s' sa neda odvodit",
                   statement->data.var_def.name);
      } else {
        statement->data.var_def.declared_type = type;
      }
    } else if (!type_compatible(declared_type, type)) {
      error_exit(ERR_SEM_TYPE, (int)statement->line,
                 "premenna '%s' ma iny typ ako jej hodnota",
                 statement->data.var_def.name);
    }
    if (symtable_lookup_current(scopes, statement->data.var_def.name) != NULL) {
      error_exit(ERR_SEM_REDEFINITION, (int)statement->line,
                 "premenna '%s' uz je v tomto bloku definovana",
                 statement->data.var_def.name);
    }
    Symbol sym;
    sym.kind = SYM_VARIABLE;
    sym.info.var.type = statement->data.var_def.declared_type;
    sym.info.var.is_mutable = statement->data.var_def.is_mutable;
    symtable_insert(scopes, statement->data.var_def.name, sym);
    break;
  }
  case NODE_ASSIGN: {
    Symbol *sym = symtable_lookup(scopes, statement->data.assign.name);
    if (sym == NULL) {
      error_exit(ERR_SEM_UNDEFINED, (int)statement->line,
                 "premenna '%s' nie je definovana",
                 statement->data.assign.name);
    }
    if (!sym->info.var.is_mutable) {
      error_exit(ERR_SEM_IMMUTABLE, (int)statement->line,
                 "do premennej '%s' (val) sa neda priradovat",
                 statement->data.assign.name);
    }
    DataType type = check_expression(statement->data.assign.value);
    if (!type_compatible(sym->info.var.type, type)) {
      error_exit(ERR_SEM_TYPE, (int)statement->line,
                 "do premennej '%s' priraduje sa hodnota ineho typu",
                 statement->data.assign.name);
    }
    break;
  }
  case NODE_IF: {
    if (check_expression(statement->data.if_stmt.cond) != TYPE_BOOL) {
      error_exit(ERR_SEM_TYPE, (int)statement->line,
                 "podmienka v if musi byt typu Boolean");
    }
    check_block(statement->data.if_stmt.then_branch);
    if (statement->data.if_stmt.else_branch != NULL) {
      check_block(statement->data.if_stmt.else_branch);
    }
    break;
  }
  case NODE_WHILE: {
    if (check_expression(statement->data.while_stmt.cond) != TYPE_BOOL) {
      error_exit(ERR_SEM_TYPE, (int)statement->line,
                 "podmienka vo while musi byt typu Boolean");
    }
    check_block(statement->data.while_stmt.body);
    break;
  }
  case NODE_RET: {
    DataType ret = current_func->return_type;
    if (ret == TYPE_UNKNOWN) {
      error_exit(ERR_SEM_TYPE, (int)statement->line,
                 "funkcia s return musi mat uvedeny navratovy typ");
    }
    if (statement->data.ret.value == NULL) {
      if (ret != TYPE_UNIT) {
        error_exit(
            ERR_SEM_TYPE, (int)statement->line,
            "samotny return je mozne pouzit len vo funkcii s typom Unit");
      }
    } else {
      DataType type = check_expression(statement->data.ret.value);
      if (ret != TYPE_UNIT && !type_compatible(ret, type)) {
        error_exit(ERR_SEM_TYPE, (int)statement->line,
                   "funkcia vracia hodnotu ineho typu");
      }
    }
    break;
  }
  case NODE_EXPR_STMT: {
    check_expression(statement->data.expr_stmt.expr);

    break;
  }

  default:
    error_exit(ERR_INTERNAL, (int)statement->line, "neznamy prikaz");
  }
}
