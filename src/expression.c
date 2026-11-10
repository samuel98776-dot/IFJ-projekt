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

static PsaItem *top_terminal(Stack *s){
    StackNode *node = s->top;
    while(node != NULL){
        PsaItem *item = (PsaItem *)node->data;
        if(item->kind == ITEM_TERM) {
            return item;
        }
        node = node->next;
    }
    return NULL;
}

static void push_mark(Stack *s){
    PsaItem *mark = item_new(ITEM_MARK, PSA_END, OP_PLUS, NULL);
    PsaItem *top = (PsaItem *)s->top->data;

    if(top->kind == ITEM_TERM){
        stack_push(s, mark);
        return;
    }
    StackNode *prev = s->top;
    StackNode *node = s->top->next;
    while(((PsaItem *)node->data)->kind != ITEM_TERM){
        prev = node;
        node = node->next;
    }
    StackNode *new_node = error_malloc(sizeof *new_node);
    new_node->data = mark;
    new_node->next = node;
    prev->next = new_node;
    s->size++;
}

static void reduce(Stack *s, size_t line){
    PsaItem *items[3];
    size_t n = 0;

    while(true) {
        PsaItem *item = (PsaItem *)stack_pop(s);

        if(item->kind == ITEM_MARK){
            free(item);
            break;
        }
        else if(n >= 3){
            error_exit(ERR_SYNTAX, line, "Syntax error in expression");
        }
        else{
            items[n] = item;
            n++;
        }
    }

    Node *result = NULL;

    if(n == 1 && items[0]->kind == ITEM_TERM && items[0]->sym == PSA_ID){
        // rule 16: E -> i
        result = items[0]->node;
    }
    else if(n == 2 && items[1]->kind == ITEM_TERM &&
            items[1]->sym == PSA_UNARY && items[0]->kind == ITEM_EXPR){
        // rules 13, 14: E -> -E, E -> !E        
        result = ast_new_unop(items[1]->op, items[0]->node);
    }
    else if(n == 3 && items[2]->kind == ITEM_EXPR &&
            items[1]->kind == ITEM_TERM && items[1]->sym <= PSA_OR &&
            items[0]->kind == ITEM_EXPR) {
        // rules 1-12: E -> E op E 
        result = ast_new_binop(items[1]->op, items[2]->node, items[0]->node);
        }
    else if(n == 3 && items[2]->kind == ITEM_TERM && 
            items[2]->sym == PSA_LPAR && items[1]->kind == ITEM_EXPR &&
            items[0]->kind == ITEM_TERM && items[0]->sym == PSA_RPAR){
        //rules 15: E -> (E)    
        result = items[1]->node;
    }
    else{
        error_exit(ERR_SYNTAX, line, "No rule matched");
    }

    for(size_t i = 0; i < n; i++){
        free(items[i]);
    }
    stack_push(s, item_new(ITEM_EXPR, PSA_END, OP_PLUS, result));
}

static Operator token_to_operator(const token_t *tok, PsaSymbol sym){
    switch(tok->type){
        case TOK_PLUS:
            return OP_PLUS;
        case TOK_MINUS:
            if(sym == PSA_UNARY){
                return OP_NEG;
            }
            else{
                return OP_MINUS;
            } 
        case TOK_MULTIPLY:
            return OP_MUL;
        case TOK_DIVIDE:
            return OP_DIV;
        case TOK_LESS:
            return OP_LESS;
        case TOK_LESSQ:
            return OP_LESS_EQ;
        case TOK_MORE:
            return OP_GREATER;
        case TOK_MOREQ:
            return OP_GREATER_EQ;
        case TOK_EQUAL:
            return OP_EQUAL;
        case TOK_UNEQUAL:
            return OP_NOT_EQUAL;
        case TOK_AND:
            return OP_AND;
        case TOK_OR:
            return OP_OR;
        case TOK_EMARK:
            return OP_NOT;
        default:
            return OP_PLUS;
    }
}

static Node *make_operand(const token_t *tok){
    Node *node = NULL;
    Literal lit;
    switch(tok->type){
        case TOK_IDENTIFIER:
            node = ast_new_var(tok->value.string);
            break;
        case TOK_WHOLE_NUM:
            lit.type = TYPE_INT;
            lit.value.int_val = tok->value.whole_num;
            node = ast_new_literal(lit);
            break;
        case TOK_DECIMAL_NUM:
            lit.type = TYPE_DOUBLE;
            lit.value.double_val = tok->value.decimal_num;
            node = ast_new_literal(lit);
            break;
        case TOK_STRING_LIT:
            lit.type = TYPE_STRING;
            lit.value.string_val = tok->value.string;
            node = ast_new_literal(lit);
            break;
        case TOK_TRUE:
            lit.type = TYPE_BOOL;
            lit.value.bool_val = true;
            node= ast_new_literal(lit);
            break;
        case TOK_FALSE:
            lit.type = TYPE_BOOL;
            lit.value.bool_val = false;
            node = ast_new_literal(lit);
            break;
        default:
            break;
        }
        if(node != NULL){
            node->line = tok->line;
        }
        return node;
    }
    
static token_t *advance(scanner_t *scanner, token_t *tok, token_t *current){
    token_free(tok);
    if(tok != current){
        return current;
    }
    *current = get_next_token(scanner);
    return current;
}

// forward declaration, parse_call is defined below psa_parse
static Node *parse_call(scanner_t *scanner, token_t *current, const char *name, size_t line);

static Node *psa_parse(scanner_t *scanner, token_t *current, token_t *first, bool in_call) {
    Stack *s = stack_init();
    token_t *tok = (first != NULL) ? first : current;
    stack_push(s, item_new(ITEM_TERM, PSA_END, OP_PLUS, NULL));
    bool prev_operand = false;

    while(true) {
        PsaSymbol in = token_to_symbol(tok, prev_operand);
        PsaItem *top = top_terminal(s);
        if(top->sym == PSA_END && (in == PSA_END || (in_call && in == PSA_RPAR))){
            break;
        }
        char action = psa_table[top->sym][in];
        switch(action){
            case '<':
                push_mark(s);
                // fall through
            case '=': {
                Node *node = NULL;
                if(in == PSA_ID && tok->type == TOK_IDENTIFIER){
                    char *name = error_strdup(tok->value.string);
                    size_t line = tok->line;
                    tok = advance(scanner, tok, current);
                    if(tok->type == TOK_L_PTHESIS){
                        node = parse_call(scanner, tok, name, line);
                    }
                    else{
                        node = ast_new_var(name);
                        node->line = line;
                    }
                    free(name);
                    stack_push(s, item_new(ITEM_TERM, PSA_ID, OP_PLUS, node));
                    prev_operand = true;
                    break;
                }
                if(in == PSA_LPAR) {
                    size_t line = tok->line;
                    tok = advance(scanner, tok, current);
                    if(tok->type == TOK_R_PTHESIS){
                        Literal lit = {0};
                        lit.type = TYPE_UNIT;
                        Node *unit = ast_new_literal(lit);
                        unit->line = line;
                        tok = advance(scanner, tok, current);
                        stack_push(s, item_new(ITEM_TERM, PSA_ID, OP_PLUS, unit));
                        prev_operand = true;
                        break;
                    }
                    stack_push(s, item_new(ITEM_TERM, PSA_LPAR, OP_PLUS, NULL));
                    prev_operand = false;
                    break;
                }
                if(in == PSA_ID){
                    node = make_operand(tok);
                }
                stack_push(s, item_new(ITEM_TERM, in, token_to_operator(tok, in), node));
                prev_operand = (in == PSA_ID || in == PSA_RPAR);
                tok = advance(scanner, tok, current);
                break;
            }
            case '>':
                reduce(s, tok->line);
                break;
            default:
                error_exit(ERR_SYNTAX, tok->line, "Syntax error in expression");
        }
    }
    PsaItem *e = (PsaItem *)stack_pop(s);
    if(e->kind != ITEM_EXPR) {
        error_exit(ERR_SYNTAX, tok->line, "Expected expression");
    }
    Node *result = e->node;
    free(e);
    free(stack_pop(s));
    stack_free(s);
    return result;
}

Node *parse_expression(scanner_t *scanner, token_t *current, token_t *first){
    return psa_parse(scanner, current, first, false);
}

static Node *parse_call(scanner_t *scanner, token_t *current, const char *name, size_t line){
    Node *call = ast_new_call(name);
    call->line = line;

    // skip "("
    advance(scanner, current, current);

    // empty call: foo()
    if(current->type == TOK_R_PTHESIS){
    advance(scanner, current, current);
    return call;
    }

    // arguments separated by ',' ended by ')'
    while(true){
        Node *arg = psa_parse(scanner, current, NULL, true);
        node_list_append(&call->data.call.args, arg);

        if(current->type == TOK_COMMA){
            advance(scanner, current, current); // next argument
        }
        else if(current->type == TOK_R_PTHESIS){
            advance(scanner, current, current); // end of the call
            break;
        }
        else {
            error_exit(ERR_SYNTAX, current->line, "Expected ',' or ')' in call");
        }
    }
    return call;
}