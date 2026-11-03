//Project: Implementation of a compiler for the imperative language IFJ26
//
//File: ast.h
//
//Authors:
//	Matej Nunhardt (xnunham00)

#ifndef AST_H
#define AST_H

#include <stdbool.h>
#include <stddef.h> 
#include "types.h"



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
        char * string_val;
        bool bool_val;
    } value;
} Literal;

typedef struct Node Node;

typedef struct {
    Node ** items;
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

};


#endif // AST_H