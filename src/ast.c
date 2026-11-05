// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: ast.h
//
// Authors:
//	Matej Nunhardt (xnunham00)

#include "ast.h"
#include <stdlib.h>
#include <string.h>

static Node *node_new(NodeKind kind) {
  Node *node = calloc(1, sizeof *node);
  if (node == NULL) {
    return NULL;
  }

  node->kind = kind;
  node->type = TYPE_UNKNOWN;
  return node;
}

Node *ast_new_binop(Operator op, Node *left, Node *right) {
  Node *node = node_new(NODE_BINOP);
  if (node == NULL) {
    return NULL;
  }

  node->data.binop.op = op;
  node->data.binop.left = left;
  node->data.binop.right = right;
  return node;
}

Node *ast_new_unop(Operator op, Node *operand) {
  Node *node = node_new(NODE_UNOP);
  if (node == NULL) {
    return NULL;
  }

  node->data.unop.op = op;
  node->data.unop.operand = operand;
  return node;
}

Node *ast_new_if(Node *cond, Node *then_branch, Node *else_branch) {
  Node *node = node_new(NODE_IF);
  if (node == NULL) {
    return NULL;
  }

  node->data.if_stmt.cond = cond;
  node->data.if_stmt.then_branch = then_branch;
  node->data.if_stmt.else_branch = else_branch;
  return node;
}

Node *ast_new_while(Node *cond, Node *body) {
  Node *node = node_new(NODE_WHILE);
  if (node == NULL) {
    return NULL;
  }

  node->data.while_stmt.body = body;
  node->data.while_stmt.cond = cond;
  return node;
}

Node *ast_new_return(Node *value) {
  Node *node = node_new(NODE_RET);
  if (node == NULL) {
    return NULL;
  }

  node->data.ret.value = value;
  return node;
}

Node *ast_new_expr_stmt(Node *expr) {
  Node *node = node_new(NODE_EXPR_STMT);
  if (node == NULL) {
    return NULL;
  }

  node->data.expr_stmt.expr = expr;
  return node;
}

static char *copy_string(const char *str) {
  if (str == NULL) {
    return NULL;
  }

  char *copy = malloc(strlen(str) + 1);
  if (copy == NULL) {
    return NULL;
  }

  strcpy(copy, str);
  return copy;
}

Node *ast_new_var(const char *name) {
  Node *node = node_new(NODE_VAR);
  if (node == NULL) {
    return NULL;
  }

  node->data.var.name = copy_string(name);
  if (node->data.var.name == NULL) {
    free(node);
    return NULL;
  }

  return node;
}

Node *ast_new_assign(const char *name, Node *value) {
  Node *node = node_new(NODE_ASSIGN);
  if (node == NULL) {
    return NULL;
  }

  node->data.assign.name = copy_string(name);
  node->data.assign.value = value;
  if (node->data.assign.name == NULL) {
    free(node);
    return NULL;
  }

  return node;
}

Node *ast_new_var_def(const char *name, bool is_mutable, DataType declared_type,
                      Node *init) {
  Node *node = node_new(NODE_VAR_DEF);
  if (node == NULL) {
    return NULL;
  }

  node->data.var_def.name = copy_string(name);
  node->data.var_def.is_mutable = is_mutable;
  node->data.var_def.declared_type = declared_type;
  node->data.var_def.init = init;
  if (node->data.var_def.name == NULL) {
    free(node);
    return NULL;
  }

  return node;
}

Node *ast_new_call(const char *name) {
  Node *node = node_new(NODE_CALL);
  if (node == NULL) {
    return NULL;
  }

  node->data.call.name = copy_string(name);
  if (node->data.call.name == NULL) {
    free(node);
    return NULL;
  }

  return node;
}

Node *ast_new_program(void) {
  Node *node = node_new(NODE_PROGRAM);
  if (node == NULL) {
    return NULL;
  }

  return node;
}

Node *ast_new_block(void) {
  Node *node = node_new(NODE_BLOCK);
  if (node == NULL) {
    return NULL;
  }

  return node;
}

Node *ast_new_literal(Literal lit) {
  Node *node = node_new(NODE_LITERAL);
  if (node == NULL) {
    return NULL;
  }

  node->data.literal.lit = lit;
  if (lit.type == TYPE_STRING) {
    node->data.literal.lit.value.string_val =
        copy_string(node->data.literal.lit.value.string_val);
    if (node->data.literal.lit.value.string_val == NULL) {
      free(node);
      return NULL;
    }
  }
  return node;
}

Node *ast_new_func_def(const char *name, Param *params, size_t param_count,
                       DataType return_type, bool is_main, Node *body) {
  Node *node = node_new(NODE_FUNC_DEF);
  if (node == NULL) {
    return NULL;
  }

  node->data.func_def.name = copy_string(name);
  if (node->data.func_def.name == NULL) {
    free(node);
    return NULL;
  }

  node->data.func_def.params = params;
  node->data.func_def.param_count = param_count;
  node->data.func_def.return_type = return_type;
  node->data.func_def.is_main = is_main;
  node->data.func_def.body = body;
  return node;
}

bool node_list_append(NodeList *list, Node *node) {
  if (list->count == list->capacity) {
    size_t new_capacity;
    if (list->capacity == 0) {
      new_capacity = 4;
    } else {
      new_capacity = list->capacity * 2;
    }

    Node **new_item = realloc(list->items, new_capacity * sizeof *list->items);
    if (new_item == NULL) {
      return false;
    }
    list->items = new_item;
    list->capacity = new_capacity;
  }
  list->items[list->count] = node;
  list->count++;
  return true;
}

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
    break;

  case NODE_FUNC_DEF:
    for (size_t i = 0; i < node->data.func_def.param_count; i++) {
      free(node->data.func_def.params[i].name);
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