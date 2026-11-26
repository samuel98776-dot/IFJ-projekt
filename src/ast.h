// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: ast.h
//
// Authors:
//   Matej Nunhardt (xnunham00)

#ifndef AST_H
#define AST_H

#include "types.h"
#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Kind of an AST node, decides which part of Node.data is valid
 */
typedef enum {
  // program structure
  NODE_PROGRAM,  // whole program, list of functions
  NODE_FUNC_DEF, // function definition
  NODE_BLOCK,    // block of statements

  // statements
  NODE_VAR_DEF,   // val / var definition
  NODE_ASSIGN,    // assignment to a variable
  NODE_IF,        // if statement
  NODE_WHILE,     // while loop
  NODE_RET,       // return statement
  NODE_EXPR_STMT, // expression used as a statement

  // expressions
  NODE_BINOP,   // binary operation
  NODE_UNOP,    // unary operation
  NODE_VAR,     // variable used in an expression
  NODE_LITERAL, // literal value
  NODE_CALL     // function call
} NodeKind;

/**
 * @brief Operator of a binary or unary operation
 */
typedef enum {
  OP_PLUS,       // +
  OP_MINUS,      // - (binary)
  OP_DIV,        // /
  OP_MUL,        // *
  OP_LESS,       // <
  OP_LESS_EQ,    // <=
  OP_GREATER,    // >
  OP_GREATER_EQ, // >=
  OP_EQUAL,      // ==
  OP_NOT_EQUAL,  // !=
  OP_AND,        // &&
  OP_OR,         // ||
  OP_NOT,        // ! (unary)
  OP_NEG,        // - (unary)
  // implicit Int to Double conversion (unary, added by semantic analysis)
  OP_INT2FLOAT
} Operator;

/**
 * @brief Literal value, type decides which member of the union is valid
 */
typedef struct {
  DataType type;
  union {
    long long int_val;
    double double_val;
    char *string_val;
    bool bool_val;
  } value; // not used for TYPE_UNIT
} Literal;

typedef struct Node Node;

/**
 * @brief Dynamic array of nodes
 */
typedef struct {
  Node **items;
  size_t count;    // number of nodes in the array
  size_t capacity; // number of allocated places
} NodeList;

/**
 * @brief Parameter of a function definition
 */
typedef struct {
  char *name;
  DataType type;
} Param;

/**
 * @brief Node of the abstract syntax tree
 *
 * kind decides which member of data is valid. type is filled in by the
 * semantic analysis, line is used in error messages.
 */
struct Node {
  NodeKind kind;
  DataType type; // TYPE_UNKNOWN until the semantic analysis
  size_t line;   // line in the source code
  union {
    struct {
      NodeList functions;
    } program;

    struct {
      char *name;
      Param *params;
      size_t param_count;
      DataType return_type; // TYPE_UNKNOWN if not written, inferred later
      bool is_main;
      Node *body;
      size_t *list_sizes; // number of parameters in each parameter list
      size_t list_count;  // number of parameter lists, 0 = no parentheses
    } func_def;

    struct {
      NodeList statements;
    } block;

    struct {
      char *name;
      bool is_mutable; // true for var, false for val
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
      Node *else_branch; // NULL if there is no else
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
      size_t *arg_list_sizes; // number of arguments in each argument list
      size_t arg_list_count;  // number of argument lists, 0 for a member
    } call;
  } data;
};

// All constructors below end the program with error 99 if the allocation fails.
// The line of the node is not set, the caller sets it.

/**
 * @brief Creates an empty program node
 * @return New node, functions are added with node_list_append
 */
Node *ast_new_program(void);

/**
 * @brief Creates a function definition node
 * @param name Function name, copied into the node
 * @param params Array of parameters, the node takes ownership of it
 * and of the names in it (both must be allocated with malloc)
 * @param param_count Number of parameters
 * @param return_type Declared return type
 * @param is_main True if the function is main
 * @param body Body of the function, the node takes ownership of it
 * @note list_sizes and list_count are set by the parser after the call
 * @return New node
 */
Node *ast_new_func_def(const char *name, Param *params, size_t param_count,
                       DataType return_type, bool is_main, Node *body);

/**
 * @brief Creates an empty block node
 * @return New node, statements are added with node_list_append
 */
Node *ast_new_block(void);

/**
 * @brief Creates a variable definition node (val/var)
 * @param name Variable name, copied into the node
 * @param is_mutable True for var, false for val
 * @param declared_type Type written in the source, TYPE_UNKNOWN if missing
 * @param init Initial value expression, the node takes ownership of it
 * @return New node
 */
Node *ast_new_var_def(const char *name, bool is_mutable, DataType declared_type,
                      Node *init);

/**
 * @brief Creates an assignment node
 * @param name Name of the assigned variable, copied into the node
 * @param value Assigned expression, the node takes ownership of it
 * @return New node
 */
Node *ast_new_assign(const char *name, Node *value);

/**
 * @brief Creates an if statement node
 * @param cond Condition, the node takes ownership of it
 * @param then_branch Block executed if the condition is true
 * @param else_branch Block executed otherwise, NULL if there is no else
 * @return New node, it takes ownership of both branches
 */
Node *ast_new_if(Node *cond, Node *then_branch, Node *else_branch);

/**
 * @brief Creates a while loop node
 * @param cond Condition, the node takes ownership of it
 * @param body Body of the loop, the node takes ownership of it
 * @return New node
 */
Node *ast_new_while(Node *cond, Node *body);

/**
 * @brief Creates a return statement node
 * @param value Returned expression, the node takes ownership of it
 * @return New node
 */
Node *ast_new_return(Node *value);

/**
 * @brief Creates a node for an expression used as a statement
 * @param expr Expression (usually a function call), the node takes ownership
 * @return New node
 */
Node *ast_new_expr_stmt(Node *expr);

/**
 * @brief Creates a binary operation node
 * @param op Operator
 * @param left Left operand, the node takes ownership of it
 * @param right Right operand, the node takes ownership of it
 * @return New node
 */
Node *ast_new_binop(Operator op, Node *left, Node *right);

/**
 * @brief Creates a unary operation node
 * @param op Operator (OP_NOT, OP_NEG or OP_INT2FLOAT)
 * @param operand Operand, the node takes ownership of it
 * @return New node
 */
Node *ast_new_unop(Operator op, Node *operand);

/**
 * @brief Creates a variable node (variable used in an expression)
 * @param name Variable name, copied into the node
 * @return New node
 */
Node *ast_new_var(const char *name);

/**
 * @brief Creates a literal node
 * @param lit Literal value, a string value (TYPE_STRING) is copied
 * @return New node
 */
Node *ast_new_literal(Literal lit);

/**
 * @brief Creates a function call node with no arguments
 * @param name Function name, copied into the node
 * @return New node, arguments are added with node_list_append
 */
Node *ast_new_call(const char *name);

/**
 * @brief Appends a node to the end of the list, grows the array if needed
 * @param list List to append to
 * @param node Node to append, the list takes ownership of it
 * @note Ends the program with error 99 if the allocation fails
 */
void node_list_append(NodeList *list, Node *node);

/**
 * @brief Frees the node and its whole subtree
 * @param node Node to free, NULL is allowed
 */
void ast_free(Node *node);

#endif // AST_H