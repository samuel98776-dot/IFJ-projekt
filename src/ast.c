// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: ast.c
//
// Authors:
//   Matej Nunhardt (xnunham00)

#include "ast.h"
#include "error.h"
#include <stdlib.h>
#include <string.h>

/**
 * @brief Allocates a new node of the given kind, common part of all
 * constructors
 * @param kind Kind of the new node
 * @return New zeroed node with type TYPE_UNKNOWN
 */
static Node *node_new(NodeKind kind) {
  Node *node = error_malloc(sizeof *node);
  // zero the node, so all pointers in data are NULL and all lists are empty,
  // then ast_free works even if some fields were never set
  memset(node, 0, sizeof *node);
  node->kind = kind;
  node->type = TYPE_UNKNOWN;
  return node;
}

Node *ast_new_binop(Operator op, Node *left, Node *right) {
  Node *node = node_new(NODE_BINOP);
  node->data.binop.op = op;
  node->data.binop.left = left;
  node->data.binop.right = right;
  return node;
}

Node *ast_new_unop(Operator op, Node *operand) {
  Node *node = node_new(NODE_UNOP);
  node->data.unop.op = op;
  node->data.unop.operand = operand;
  return node;
}

Node *ast_new_if(Node *cond, Node *then_branch, Node *else_branch) {
  Node *node = node_new(NODE_IF);
  node->data.if_stmt.cond = cond;
  node->data.if_stmt.then_branch = then_branch;
  node->data.if_stmt.else_branch = else_branch;
  return node;
}

Node *ast_new_while(Node *cond, Node *body) {
  Node *node = node_new(NODE_WHILE);
  node->data.while_stmt.body = body;
  node->data.while_stmt.cond = cond;
  return node;
}

Node *ast_new_return(Node *value) {
  Node *node = node_new(NODE_RET);
  node->data.ret.value = value;
  return node;
}

Node *ast_new_expr_stmt(Node *expr) {
  Node *node = node_new(NODE_EXPR_STMT);
  node->data.expr_stmt.expr = expr;
  return node;
}

Node *ast_new_var(const char *name) {
  Node *node = node_new(NODE_VAR);
  node->data.var.name = error_strdup(name);
  return node;
}

Node *ast_new_assign(const char *name, Node *value) {
  Node *node = node_new(NODE_ASSIGN);
  node->data.assign.name = error_strdup(name);
  node->data.assign.value = value;
  return node;
}

Node *ast_new_var_def(const char *name, bool is_mutable, DataType declared_type,
                      Node *init) {
  Node *node = node_new(NODE_VAR_DEF);
  node->data.var_def.name = error_strdup(name);
  node->data.var_def.is_mutable = is_mutable;
  node->data.var_def.declared_type = declared_type;
  node->data.var_def.init = init;
  return node;
}

Node *ast_new_call(const char *name) {
  Node *node = node_new(NODE_CALL);
  node->data.call.name = error_strdup(name);
  return node;
}

Node *ast_new_program(void) {
  Node *node = node_new(NODE_PROGRAM);
  return node;
}

Node *ast_new_block(void) {
  Node *node = node_new(NODE_BLOCK);
  return node;
}

Node *ast_new_literal(Literal lit) {
  Node *node = node_new(NODE_LITERAL);
  node->data.literal.lit = lit;

  // the node gets its own copy of the string, the caller frees the original
  if (lit.type == TYPE_STRING) {
    node->data.literal.lit.value.string_val =
        error_strdup(node->data.literal.lit.value.string_val);
  }
  return node;
}

Node *ast_new_func_def(const char *name, Param *params, size_t param_count,
                       DataType return_type, bool is_main, Node *body) {
  Node *node = node_new(NODE_FUNC_DEF);
  node->data.func_def.name = error_strdup(name);

  node->data.func_def.params = params;
  node->data.func_def.param_count = param_count;
  node->data.func_def.return_type = return_type;
  node->data.func_def.is_main = is_main;
  node->data.func_def.body = body;
  return node;
}

void node_list_append(NodeList *list, Node *node) {
  if (list->count == list->capacity) {
    size_t new_capacity;
    // start with 4 places, then double the capacity each time it is full
    if (list->capacity == 0) {
      new_capacity = 4;
    } else {
      new_capacity = list->capacity * 2;
    }

    list->items =
        error_realloc(list->items, new_capacity * sizeof *list->items);
    list->capacity = new_capacity;
  }
  list->items[list->count] = node;
  list->count++;
}

/**
 * @brief Frees all nodes in the list and the array itself
 * @param list List to free, the list structure itself is not freed
 */
static void node_list_free(NodeList *list) {
  for (size_t i = 0; i < list->count; i++) {
    ast_free(list->items[i]);
  }
  free(list->items);
}

void ast_free(Node *node) {
  if (node == NULL) {
    return;
  }

  switch (node->kind) {
  case NODE_PROGRAM:
    node_list_free(&node->data.program.functions);
    break;

  case NODE_BLOCK:
    node_list_free(&node->data.block.statements);
    break;

  case NODE_CALL:
    free(node->data.call.name);
    node_list_free(&node->data.call.args);
    free(node->data.call.arg_list_sizes);
    break;

  case NODE_FUNC_DEF:
    for (size_t i = 0; i < node->data.func_def.param_count; i++) {
      free(node->data.func_def.params[i].name);
      free(node->data.func_def.list_sizes);
    }
    free(node->data.func_def.params);
    free(node->data.func_def.name);
    ast_free(node->data.func_def.body);
    break;

  case NODE_VAR_DEF:
    free(node->data.var_def.name);
    ast_free(node->data.var_def.init);
    break;

  case NODE_ASSIGN:
    free(node->data.assign.name);
    ast_free(node->data.assign.value);
    break;

  case NODE_IF:
    ast_free(node->data.if_stmt.cond);
    ast_free(node->data.if_stmt.else_branch);
    ast_free(node->data.if_stmt.then_branch);
    break;

  case NODE_WHILE:
    ast_free(node->data.while_stmt.body);
    ast_free(node->data.while_stmt.cond);
    break;

  case NODE_RET:
    ast_free(node->data.ret.value);
    break;

  case NODE_EXPR_STMT:
    ast_free(node->data.expr_stmt.expr);
    break;

  case NODE_BINOP:
    ast_free(node->data.binop.left);
    ast_free(node->data.binop.right);
    break;

  case NODE_UNOP:
    ast_free(node->data.unop.operand);
    break;

  case NODE_VAR:
    free(node->data.var.name);
    break;

  case NODE_LITERAL:
    if (node->data.literal.lit.type == TYPE_STRING) {
      free(node->data.literal.lit.value.string_val);
    }
    break;
  }
  free(node);
}