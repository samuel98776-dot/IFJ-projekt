// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: expression.c
//
// Authors:
//          Matej Nunhardt (xnunham00)

#include "expression.h"
#include "stack.h"
#include "error.h"
#include <stdlib.h>

typedef enum {
    PSA_MUL,
    PSA_ADD,
    PSA_REL,
    PSA_EQ,
    PSA_AND,
    PSA_OR,
    PSA_UNARY,
    PSA_LPAR,
    PSA_RPAR,
    PSA_ID,
    PSA_END,
    PSA_COUNT
} PsaSymbol;


// ai prompt
static const char psa_table[PSA_COUNT][PSA_COUNT] = {
    //            MUL  ADD  REL  EQ   AND  OR   UNA  (    )    i    $
    /* MUL   */ {'>', '>', '>', '>', '>', '>', '<', '<', '>', '<', '>'},
    /* ADD   */ {'<', '>', '>', '>', '>', '>', '<', '<', '>', '<', '>'},
    /* REL   */ {'<', '<', ' ', '>', '>', '>', '<', '<', '>', '<', '>'},
    /* EQ    */ {'<', '<', '<', ' ', '>', '>', '<', '<', '>', '<', '>'},
    /* AND   */ {'<', '<', '<', '<', '>', '>', '<', '<', '>', '<', '>'},
    /* OR    */ {'<', '<', '<', '<', '<', '>', '<', '<', '>', '<', '>'},
    /* UNARY */ {'>', '>', '>', '>', '>', '>', '<', '<', '>', '<', '>'},
    /* (     */ {'<', '<', '<', '<', '<', '<', '<', '<', '=', '<', ' '},
    /* )     */ {'>', '>', '>', '>', '>', '>', ' ', ' ', '>', ' ', '>'},
    /* i     */ {'>', '>', '>', '>', '>', '>', ' ', ' ', '>', ' ', '>'},
    /* $     */ {'<', '<', '<', '<', '<', '<', '<', '<', ' ', '<', ' '},
};

typedef enum {
    ITEM_TERM,
    ITEM_MARK,
    ITEM_EXPR
} PsaItemKind;

typedef struct {
    PsaItemKind kind;
    PsaSymbol sym;
    Operator op;
    Node *node;
} PsaItem;

static PsaItem *item_new(PsaItemKind kind, PsaSymbol sym, Operator op, Node *node){
    PsaItem *item = error_malloc(sizeof *item);
    item->node = node;
    item->op = op;
    item->sym = sym;
    item->kind = kind;
    return item;
}

static PsaSymbol token_to_symbol(const token_t *tok, bool prev_operand){
    switch(tok->type){
        case TOK_MULTIPLY:
        case TOK_DIVIDE:
            return PSA_MUL;
        case TOK_PLUS:
            return PSA_ADD;
        case TOK_MINUS:
            if(prev_operand) {
                return PSA_ADD;
            }
            else{
                return PSA_UNARY;
            }
        case TOK_LESS:
        case TOK_LESSQ:
        case TOK_MORE:
        case TOK_MOREQ:
            return PSA_REL;
        case TOK_EQUAL:
        case TOK_UNEQUAL:
            return PSA_EQ;
        case TOK_AND:
            return PSA_AND;
        case TOK_OR:
            return PSA_OR;
        case TOK_EMARK:
            return PSA_UNARY;
        case TOK_L_PTHESIS:
            return PSA_LPAR;
        case TOK_R_PTHESIS:
            return PSA_RPAR;
        case TOK_IDENTIFIER:
        case TOK_WHOLE_NUM:
        case TOK_DECIMAL_NUM:
        case TOK_STRING_LIT:
        case TOK_TRUE:
        case TOK_FALSE:
            return PSA_ID;
        default:
            return PSA_END;

    }
}