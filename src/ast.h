// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: ast.h
//
// Authors:
//	Matej Nunhardt (xnunham00)

#ifndef AST_H
#define AST_H

#include "types.h"
#include <stdbool.h>
#include <stddef.h>

typedef enum {

  NODE_PROGRAM,
  NODE_FUNC_DEF,
  NODE_BLOCK,

  NODE_VAR_DEF,
  NODE_ASSIGN,
  NODE_IF,
  NODE_WHILE,
  NODE_RET,
  NODE_EXPR_STMT,

  NODE_BINOP,
  NODE_UNOP,
  NODE_VAR,
  NODE_LITERAL,
  NODE_CALL

} NodeKind;

typedef enum {
  OP_PLUS,
  OP_MINUS,
  OP_DIV,
  OP_MUL,
  OP_LESS,
  OP_LESS_EQ,
  OP_GREATER,
  OP_GREATER_EQ,
  OP_EQUAL,
  OP_NOT_EQUAL,
  OP_AND,
  OP_OR,
  OP_NOT,
  OP_NEG
} Operator;

typedef struct {
  DataType type;
  union {
    long long int_val;
    double double_val;
    char *string_val;
    bool bool_val;
  } value;
} Literal;

typedef struct Node Node;

typedef struct {
  Node **items;
  size_t count;
  size_t capacity;
} NodeList;

typedef struct {
  char *name;
  DataType type;
} Param;

struct Node {
  NodeKind kind;
  DataType type;
  size_t line; 
  union {
    struct {
      NodeList functions;
    } program;

    struct {
      char *name;
      Param *params;
      size_t param_count;
      DataType return_type;
      bool is_main;
      Node *body;
    } func_def;

    struct {
      NodeList statements;
    } block;

    struct {
      char *name;
      bool is_mutable;
      DataType declared_type;
      Node *init;
    } var_def;

    struct {
      char *name;
      Node *value;
    } assign;

    struct {
      Node *cond;
      Node *then_branch;
      Node *else_branch;
    } if_stmt;

    struct {
      Node *cond;
      Node *body;
    } while_stmt;

    struct {
      Node *value;
    } ret;

    struct {
      Node *expr;
    } expr_stmt;

    struct {
      Operator op;
      Node *left;
      Node *right;
    } binop;

    struct {
      Operator op;
      Node *operand;
    } unop;

    struct {
      char *name;
    } var;

    struct {
      Literal lit;
    } literal;

    struct {
      char *name;
      NodeList args;
    } call;
  } data;
};

Node *ast_new_program(void);

Node *ast_new_func_def(const char *name, Param *params, size_t param_count,
                       DataType return_type, bool is_main, Node *body);

Node *ast_new_block(void);

Node *ast_new_var_def(const char *name, bool is_mutable, DataType declared_type,
                      Node *init);

Node *ast_new_assign(const char *name, Node *value);

Node *ast_new_if(Node *cond, Node *then_branch, Node *else_branch);

Node *ast_new_while(Node *cond, Node *body);

Node *ast_new_return(Node *value);

Node *ast_new_expr_stmt(Node *expr);

Node *ast_new_binop(Operator op, Node *left, Node *right);

Node *ast_new_unop(Operator op, Node *operand);

Node *ast_new_var(const char *name);

Node *ast_new_literal(Literal lit);

Node *ast_new_call(const char *name);

bool node_list_append(NodeList *list, Node *node);

void ast_free(Node *node);

#endif // AST_H