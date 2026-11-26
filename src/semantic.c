// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: semantic.c
//
// Authors:
//	Anton Kučík (xkucika00)

#include "semantic.h"
#include "error.h"
#include "scanner.h"
#include "symtable.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/** @brief State of checking a function body */
typedef enum {
  FUNC_UNCHECKED,   /**< body not checked yet */
  FUNC_IN_PROGRESS, /**< body is being checked right now */
  FUNC_DONE         /**< body checked, return type known */
} FuncState;

/** @brief Record of a function in the function table */
typedef struct FuncSymbol {
  Param *params;        /**< parameters of the function */
  size_t param_count;   /**< number of parameters */
  DataType return_type; /**< return type, TYPE_UNKNOWN until inferred */
  Node *def;            /**< definition in the AST, NULL for built-ins */
  FuncState state;      /**< state of checking the body */
  struct FuncSymbol
      *caller; /**< function that started checking this one, or NULL */
} FuncSymbol;

static void check_function(FuncSymbol *fs);
static DataType check_block(Node *block);
static DataType check_statements(Node *block);
static DataType check_statement(Node *stmt);
static DataType check_expression(Node *expr);
static void convert_if_needed(Node **slot, DataType target);
/* Parameters of the built-in functions. */

static Param p_any[] = {{"value", TYPE_ANY}};
static Param p_double[] = {{"value", TYPE_DOUBLE}};
static Param p_string[] = {{"value", TYPE_STRING}};
static Param p_substr[] = {
    {"value", TYPE_STRING}, {"start", TYPE_INT}, {"end", TYPE_INT}};
static Param p_ord[] = {{"value", TYPE_STRING}, {"index", TYPE_INT}};
static Param p_int[] = {{"code", TYPE_INT}};

/** Table of all functions, only its global scope is used. */
static Symtable *functions = NULL;

/** Records of the functions defined in the program. */
static FuncSymbol *user_funcs = NULL;

/** Stack of scopes with local variables of the checked function. */
static Symtable *scopes = NULL;

/** Function whose body is being checked right now. */
static FuncSymbol *current_func = NULL;

/** Counter for unique variable names (x$0, x$1, ...). */
static unsigned var_counter = 0;

static FuncSymbol builtins[] = {
    {p_any, 1, TYPE_UNIT, NULL, FUNC_DONE, NULL},      // print
    {NULL, 0, TYPE_STRING, NULL, FUNC_DONE, NULL},     // readLine
    {NULL, 0, TYPE_INT, NULL, FUNC_DONE, NULL},        // readInt
    {NULL, 0, TYPE_DOUBLE, NULL, FUNC_DONE, NULL},     // readDouble
    {p_any, 1, TYPE_STRING, NULL, FUNC_DONE, NULL},    // toStr
    {p_double, 1, TYPE_INT, NULL, FUNC_DONE, NULL},    // toInt
    {p_string, 1, TYPE_INT, NULL, FUNC_DONE, NULL},    // strLength
    {p_substr, 3, TYPE_STRING, NULL, FUNC_DONE, NULL}, // subStr
    {p_ord, 2, TYPE_INT, NULL, FUNC_DONE, NULL},       // ord
    {p_int, 1, TYPE_STRING, NULL, FUNC_DONE, NULL},    // chr
    {NULL, 0, TYPE_BOOL, NULL, FUNC_DONE, NULL},       // readBoolean
    {p_double, 1, TYPE_DOUBLE, NULL, FUNC_DONE, NULL}  // floor (valmem)
};

static const char *builtins_names[] = {
    "print",     "readLine", "readInt", "readDouble", "toStr", "toInt",
    "strLength", "subStr",   "ord",     "chr",  "readBoolean","$floor" };

/**
 * @brief Inserts a function into the function table
 * @param name name of the function
 * @param fs   record of the function
 * @return false if a function with this name already exists
 */
static bool add_function(const char *name, FuncSymbol *fs) {
  Symbol sym = {0};
  sym.kind = SYM_FUNCTION;
  sym.func = fs;
  return symtable_insert(functions, name, sym) != NULL;
}

/**
 * @brief Finds a function in the function table
 * @param name name of the function
 * @return record of the function, or NULL if it does not exist
 */
static FuncSymbol *find_function(const char *name) {
  Symbol *sym = symtable_lookup(functions, name);
  return sym != NULL ? sym->func : NULL;
}

/** @brief Puts the built-in functions into the function table */

static void add_builtins(void) {
  size_t count = sizeof(builtins) / sizeof(builtins[0]);
  for (size_t idx = 0; idx < count; idx++) {
    add_function(builtins_names[idx], &builtins[idx]);
  }
}

void semantic_free(void) {
  symtable_destroy(scopes);
  scopes = NULL;
  symtable_destroy(functions);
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
    user_funcs[index].caller = NULL;

    if (!add_function(f->data.func_def.name, &user_funcs[index])) {
      error_exit(ERR_SEM_REDEFINITION, (int)f->line,
                 "Function '%s' is already defined", f->data.func_def.name);
    }
    Param *params = f->data.func_def.params;
    size_t param_count = f->data.func_def.param_count;
    for (size_t idx_ = 0; idx_ < param_count; idx_++) {
      for (size_t idx_in = idx_ + 1; idx_in < param_count; idx_in++) {
        if (strcmp(params[idx_].name, params[idx_in].name) == 0) {
          error_exit(ERR_SEM_REDEFINITION, (int)f->line,
                     "Parameter '%s' is defined twice", params[idx_].name);
        }
      }
    }
  }
}

/**
 * @brief Checks the @main function: exactly one, no parameters, returns Unit
 * @param root root of the program tree
 * @return definition node of the @main function
 */

static Node *check_main(Node *root) {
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
    error_exit(ERR_SEM_UNDEFINED, LINE_UNKNOWN, "Missing function @main");
  } else if (main_count > 1) {
    error_exit(ERR_SEM_REDEFINITION, (int)main_function->line,
               "Function @main is defined more than once");
  } else if (main_function->data.func_def.param_count != 0) {
    error_exit(ERR_SEM_ARGUMENTS, (int)main_function->line,
               "Function @main must not have parameters");
  } else if (main_function->data.func_def.return_type != TYPE_UNIT &&
             main_function->data.func_def.return_type != TYPE_UNKNOWN) {
    error_exit(ERR_SEM_TYPE, (int)main_function->line,
               "Function @main must return Unit");
  }
  return main_function;
}

void semantic_analyze(Node *root) {
  functions = symtable_create();
  add_builtins();
  register_functions(root);
  Node *main_def = check_main(root);
  for (size_t i = 0; i < root->data.program.functions.count; i++) {
    check_function(&user_funcs[i]);
  }
  if (main_def->data.func_def.return_type != TYPE_UNIT) {
    error_exit(ERR_SEM_TYPE, (int)main_def->line,
               "Function @main must return Unit");
  }
  semantic_free();
}

/**
 * @brief Checks if a value of one type can be stored where another is expected
 * @param target expected type
 * @param value  type of the value
 * @return true if the types are the same or the value is Int and Double is
 * expected
 */

static bool type_compatible(DataType target, DataType value) {
  if (target == value || (target == TYPE_DOUBLE && value == TYPE_INT)) {
    return true;
  }
  return false;
}

/**
 * @brief Creates a unique name for a variable, e.g. x$3
 * @param name original name
 * @return new string, the caller frees it
 */

static char *make_unique_name(const char *name) {
  char *unique = error_malloc(strlen(name) + 12);
  sprintf(unique, "%s$%u", name, var_counter);
  var_counter++;
  return unique;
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

  FuncSymbol *saved_func = current_func;
  fs->caller = current_func;
  Symtable *saved_scopes = scopes;
  scopes = symtable_create();
  fs->state = FUNC_IN_PROGRESS;
  current_func = fs;
  symtable_scope_push(scopes);

  for (size_t index = 0; index < fs->param_count; index++) {
    char *original = fs->params[index].name;
    char *unique = make_unique_name(original);
    Symbol sym = {0};
    sym.kind = SYM_VARIABLE;
    sym.type = fs->params[index].type;
    sym.is_mutable = false;
    sym.unique_name = unique;
    symtable_insert(scopes, original, sym);
    fs->params[index].name = unique;
    free(original);
  }

  Node *body = fs->def->data.func_def.body;
  DataType result;

  if (body->kind == NODE_BLOCK) {
    // parameters and the top level of the body share one scope
    // so 'val x' in the body redefines parameter 'x'
    result = check_statements(body);
  } else {
    result = check_expression(body);
  }
  symtable_scope_pop(scopes);
  if (fs->return_type == TYPE_UNIT || result == TYPE_ANY) {

    // Unit: the result is discarded; ANY: every return was already checked

  } else if (fs->return_type == TYPE_UNKNOWN) {
    if (result == TYPE_UNKNOWN) {
      error_exit(ERR_SEM_TYPE, (int)fs->def->line,
                 "Cannot infer return type of function '%s'",
                 fs->def->data.func_def.name);
    }
    fs->return_type = result;
    fs->def->data.func_def.return_type = result;
  } else if (!type_compatible(fs->return_type, result)) {
    error_exit(ERR_SEM_TYPE, (int)fs->def->line,
               "Function '%s' returns a value of a different type",
               fs->def->data.func_def.name);
  }
  if (fs->return_type == TYPE_DOUBLE && result == TYPE_INT) {
    if (body->kind == NODE_BLOCK) {
      NodeList *statements = &body->data.block.statements;
      Node *last = statements->items[statements->count - 1];
      convert_if_needed(&last->data.expr_stmt.expr, TYPE_DOUBLE);
    } else {
      convert_if_needed(&fs->def->data.func_def.body, TYPE_DOUBLE);
    }
  }
  fs->state = FUNC_DONE;
  symtable_destroy(scopes);
  scopes = saved_scopes;
  current_func = saved_func;
}

/**
 * @brief Checks all statements of a block in the current scope
 *
 * Does not open a new scope, used for the top level of a function body,
 * which shares the scope with the parameters
 *
 * @param block block node
 * @return result of the last statement, see check_block
 */
static DataType check_statements(Node *block) {
  DataType result = TYPE_UNIT;
  for (size_t index = 0; index < block->data.block.statements.count; index++) {
    result = check_statement(block->data.block.statements.items[index]);
  }
  return result;
}

/**
 * @brief Checks all statements of a block in its own scope
 * @param block block node
 * @return result of the last statement: its type, TYPE_UNIT,
 *         TYPE_ANY if it always returns, or TYPE_UNKNOWN for a bad if
 */

static DataType check_block(Node *block) {
  symtable_scope_push(scopes);
  DataType result = check_statements(block);
  symtable_scope_pop(scopes);
  return result;
}

/**
 * @brief Wraps an Int expression into an Int to Double conversion if a Double
 *        is expected
 * @param slot   pointer to the place where the expression is stored
 * @param target type that is expected there
 */
static void convert_if_needed(Node **slot, DataType target) {
  if (target == TYPE_DOUBLE && (*slot)->type == TYPE_INT) {
    Node *conv = ast_new_unop(OP_INT2FLOAT, *slot);
    conv->type = TYPE_DOUBLE;
    conv->line = (*slot)->line;
    *slot = conv;
  }
}
/**
 * @brief Checks one statement of a block
 * @param statement statement node
 * @return result of the statement, see check_block
 */

static DataType check_statement(Node *statement) {

  DataType result = TYPE_UNIT;

  switch (statement->kind) {

  case NODE_VAR_DEF: {
    DataType type = check_expression(statement->data.var_def.init);
    DataType declared_type = statement->data.var_def.declared_type;
    if (declared_type == TYPE_UNKNOWN) {
      if (type == TYPE_UNKNOWN) {
        error_exit(ERR_SEM_TYPE, (int)statement->line,
                   "Cannot infer type of variable '%s'",
                   statement->data.var_def.name);
      } else {
        statement->data.var_def.declared_type = type;
      }
    } else if (!type_compatible(declared_type, type)) {
      error_exit(ERR_SEM_TYPE, (int)statement->line,
                 "Variable '%s' has a different type than its value",
                 statement->data.var_def.name);
    }
    convert_if_needed(&statement->data.var_def.init,
                      statement->data.var_def.declared_type);
    if (symtable_lookup_current(scopes, statement->data.var_def.name) != NULL) {
      error_exit(ERR_SEM_REDEFINITION, (int)statement->line,
                 "Variable '%s' is already defined in this block",
                 statement->data.var_def.name);
    }
    char *original = statement->data.var_def.name;
    char *unique = make_unique_name(original);
    Symbol sym = {0};
    sym.kind = SYM_VARIABLE;
    sym.type = statement->data.var_def.declared_type;
    sym.is_mutable = statement->data.var_def.is_mutable;
    sym.unique_name = unique;
    symtable_insert(scopes, original, sym);
    statement->data.var_def.name = unique;
    free(original);
    break;
  }
  case NODE_ASSIGN: {
    Symbol *sym = symtable_lookup(scopes, statement->data.assign.name);
    if (sym == NULL) {
      error_exit(ERR_SEM_UNDEFINED, (int)statement->line,
                 "Variable '%s' is not defined", statement->data.assign.name);
    }
    if (!sym->is_mutable) {
      error_exit(ERR_SEM_IMMUTABLE, (int)statement->line,
                 "Cannot assign to immutable variable '%s' (val)",
                 statement->data.assign.name);
    }
    DataType type = check_expression(statement->data.assign.value);
    if (!type_compatible(sym->type, type)) {
      error_exit(ERR_SEM_TYPE, (int)statement->line,
                 "Assigning a value of a different type to variable '%s'",
                 statement->data.assign.name);
    }
    convert_if_needed(&statement->data.assign.value, sym->type);
    free(statement->data.assign.name);
    statement->data.assign.name = error_strdup(sym->unique_name);
    break;
  }
  case NODE_IF: {
    if (check_expression(statement->data.if_stmt.cond) != TYPE_BOOL) {
      error_exit(ERR_SEM_TYPE, (int)statement->line,
                 "Condition in if must be of type Boolean");
    }
    DataType then_result = check_block(statement->data.if_stmt.then_branch);
    DataType else_result = TYPE_UNIT;
    if (statement->data.if_stmt.else_branch != NULL) {
      else_result = check_block(statement->data.if_stmt.else_branch);
    }
    if (then_result == TYPE_ANY && else_result == TYPE_ANY) {
      result = TYPE_ANY;
    } else if (then_result == TYPE_UNIT && else_result == TYPE_UNIT) {
      result = TYPE_UNIT;
    } else {
      result = TYPE_UNKNOWN;
    }
    break;
  }
  case NODE_WHILE: {
    if (check_expression(statement->data.while_stmt.cond) != TYPE_BOOL) {
      error_exit(ERR_SEM_TYPE, (int)statement->line,
                 "Condition in while must be of type Boolean");
    }
    check_block(statement->data.while_stmt.body);
    break;
  }
  case NODE_RET: {
    DataType ret = current_func->return_type;
    if (ret == TYPE_UNKNOWN) {
      error_exit(ERR_SEM_TYPE, (int)statement->line,
                 "Function with return must have an explicit return type");
    }
    if (statement->data.ret.value == NULL) {
      if (ret != TYPE_UNIT) {
        error_exit(ERR_SEM_TYPE, (int)statement->line,
                   "Return without a value is allowed only in a function of "
                   "type Unit");
      }
    } else {
      DataType type = check_expression(statement->data.ret.value);
      if (ret != TYPE_UNIT && !type_compatible(ret, type)) {
        error_exit(ERR_SEM_TYPE, (int)statement->line,
                   "Function returns a value of a different type");
      }
      if (ret != TYPE_UNIT) {
        convert_if_needed(&statement->data.ret.value, ret);
      }
    }
    result = TYPE_ANY;
    break;
  }
  case NODE_EXPR_STMT: {
    result = check_expression(statement->data.expr_stmt.expr);

    break;
  }

  default:
    error_exit(ERR_INTERNAL, (int)statement->line, "Unknown statement");
  }
  return result;
}

/** @brief Checks if a type is Int or Double */
static bool is_numeric(DataType t) { return t == TYPE_INT || t == TYPE_DOUBLE; }

/**
 * @brief Checks that a call has the same argument lists as the definition
 *        (PARAMLISTS), error 5 otherwise
 * @param call call node
 * @param fs   called function
 */
static void check_arg_lists(Node *call, FuncSymbol *fs) {
  size_t def_count = 1;
  size_t *def_sizes = &fs->param_count;
  if (fs->def != NULL) {
    def_count = fs->def->data.func_def.list_count;
    def_sizes = fs->def->data.func_def.list_sizes;
  }

  if (call->data.call.arg_list_count != def_count) {
    error_exit(ERR_SEM_ARGUMENTS, (int)call->line,
               "Function '%s' has %zu parameter lists, the call has %zu",
               call->data.call.name, def_count, call->data.call.arg_list_count);
  }
  for (size_t i = 0; i < def_count; i++) {
    if (call->data.call.arg_list_sizes[i] != def_sizes[i]) {
      error_exit(
          ERR_SEM_ARGUMENTS, (int)call->line,
          "Argument list %zu of function '%s' has a wrong number of arguments",
          i + 1, call->data.call.name);
    }
  }
}

/**
 * @brief Checks an expression and finds its type
 *
 * The type is also written into the node, the code generator uses it.
 *
 * @param expr expression node
 * @return type of the expression
 */

static DataType check_expression(Node *expr) {
  DataType type = TYPE_UNKNOWN;
  switch (expr->kind) {
  case NODE_LITERAL: {
    type = expr->data.literal.lit.type;
    break;
  }
  case NODE_VAR: {
    Symbol *sym = symtable_lookup(scopes, expr->data.var.name);
    if (sym == NULL) {
      if (find_function(expr->data.var.name) != NULL) {
        Node *call = ast_new_call(expr->data.var.name);
        call->line = expr->line;
        free(expr->data.var.name);
        *expr = *call;
        free(call);
        type = check_expression(expr);
        break;
      }
      error_exit(ERR_SEM_UNDEFINED, (int)expr->line,
                 "Variable '%s' is not defined", expr->data.var.name);
    }
    type = sym->type;
    free(expr->data.var.name);
    expr->data.var.name = error_strdup(sym->unique_name);
    break;
  }

  case NODE_BINOP: {
    DataType left = check_expression(expr->data.binop.left);
    DataType right = check_expression(expr->data.binop.right);

    switch (expr->data.binop.op) {
    case OP_PLUS:
    case OP_MINUS:
    case OP_MUL:
    case OP_DIV:
      if (left == TYPE_INT && right == TYPE_INT) {
        type = TYPE_INT;
      } else if (is_numeric(left) && is_numeric(right)) {
        type = TYPE_DOUBLE;
        convert_if_needed(&expr->data.binop.left, TYPE_DOUBLE);
        convert_if_needed(&expr->data.binop.right, TYPE_DOUBLE);
      } else if (expr->data.binop.op == OP_PLUS && left == TYPE_STRING &&
                 right == TYPE_STRING) {
        type = TYPE_STRING;
      } else {
        error_exit(ERR_SEM_TYPE, (int)expr->line, "Incompatible operand types");
      }

      break;
    case OP_LESS:
    case OP_LESS_EQ:
    case OP_GREATER:
    case OP_GREATER_EQ:
      if ((is_numeric(right) && is_numeric(left)) ||
          (left == TYPE_STRING && right == TYPE_STRING)) {
        type = TYPE_BOOL;
        if (is_numeric(left) && is_numeric(right) && left != right) {
          convert_if_needed(&expr->data.binop.left, TYPE_DOUBLE);
          convert_if_needed(&expr->data.binop.right, TYPE_DOUBLE);
        }
      } else {
        error_exit(ERR_SEM_TYPE, (int)expr->line,
                   "Only numbers and strings can be compared");
      }
      break;
    case OP_EQUAL:
    case OP_NOT_EQUAL:
      if (left == right || (is_numeric(left) && is_numeric(right))) {
        type = TYPE_BOOL;
        if (is_numeric(left) && is_numeric(right) && left != right) {
          convert_if_needed(&expr->data.binop.left, TYPE_DOUBLE);
          convert_if_needed(&expr->data.binop.right, TYPE_DOUBLE);
        }
      } else {
        error_exit(ERR_SEM_TYPE, (int)expr->line,
                   "Only values of the same type can be compared");
      }
      break;
    case OP_AND:
    case OP_OR:
      if (left == TYPE_BOOL && right == TYPE_BOOL) {
        type = TYPE_BOOL;
      } else {
        error_exit(ERR_SEM_TYPE, (int)expr->line,
                   "Operators && and || require Boolean operands");
      }
      break;
    default:
      break;
    }
    break;
  }
  case NODE_UNOP: {
    DataType operand = check_expression(expr->data.unop.operand);

    switch (expr->data.unop.op) {
    case OP_NEG:
      if (is_numeric(operand)) {
        type = operand;
      } else {
        error_exit(ERR_SEM_TYPE, (int)expr->line,
                   "Unary minus requires a numeric operand");
      }
      break;
    case OP_NOT:
      if (operand == TYPE_BOOL) {
        type = TYPE_BOOL;
      } else {
        error_exit(ERR_SEM_TYPE, (int)expr->line,
                   "Operator ! requires a Boolean operand");
      }
      break;
    default:
      break;
    }
    break;
  }
  case NODE_CALL: {
    FuncSymbol *fs = find_function(expr->data.call.name);
    if (fs == NULL) {
      error_exit(ERR_SEM_UNDEFINED, (int)expr->line,
                 "Function '%s' is not defined", expr->data.call.name);
    }
    // VALMEM member x.toInt: a built-in call without an argument list
    bool is_member = fs->def == NULL && expr->data.call.arg_list_count == 0 &&
                     expr->data.call.args.count == 1;
    if (!is_member) {
      check_arg_lists(expr, fs);
    }
    size_t arg_count = expr->data.call.args.count;
    if (arg_count != fs->param_count) {
      error_exit(ERR_SEM_ARGUMENTS, (int)expr->line,
                 "Function '%s' expects %zu arguments, got %zu",
                 expr->data.call.name, fs->param_count, arg_count);
    }
    for (size_t i = 0; i < arg_count; i++) {
      DataType arg_type = check_expression(expr->data.call.args.items[i]);
      DataType param_type = fs->params[i].type;
      if (is_member) {
        // the value before '.' must have exactly the member's type
        if (param_type != TYPE_ANY && arg_type != param_type) {
          error_exit(ERR_SEM_TYPE, (int)expr->line,
                     "Member '%s' is not available for a value of this type",
                     expr->data.call.name);
        }
      } else if (param_type != TYPE_ANY &&
                 !type_compatible(param_type, arg_type)) {
        error_exit(ERR_SEM_ARGUMENTS, (int)expr->line,
                   "Argument %zu of function '%s' has a wrong type", i + 1,
                   expr->data.call.name);
      }
      convert_if_needed(&expr->data.call.args.items[i], param_type);
    }
    if (fs->state == FUNC_IN_PROGRESS) {
      if (fs->return_type == TYPE_UNKNOWN) {
        error_exit(ERR_SEM_TYPE, (int)expr->line,
                   "Recursive function '%s' must have an explicit return type",
                   expr->data.call.name);
      }
      for (FuncSymbol *p = current_func; p != fs; p = p->caller) {
        if (p->return_type == TYPE_UNKNOWN) {
          error_exit(
              ERR_SEM_TYPE, (int)expr->line,
              "Recursive function '%s' must have an explicit return type",
              p->def->data.func_def.name);
        }
      }
    }
    if (fs->def != NULL && fs->state == FUNC_UNCHECKED) {
      check_function(fs);
    }

    type = fs->return_type;
    break;
  }

  default:
    break;
  }
  expr->type = type;
  return type;
}
