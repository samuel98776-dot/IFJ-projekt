// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: expression.c
//
// Authors:
//   Matej Nunhardt (xnunham00)
//   Jakub Jastrabík (xjastrj00)

#include "expression.h"
#include "error.h"
#include "stack.h"
#include <stdlib.h>
#include <string.h>

// Precedence syntax analysis (PSA)
//
// The stack holds terminals, marks '<' and
// nonterminals E. In each step the
// action is looked up in psa_table by the topmost
// terminal on the stack (row)
// and the input symbol (column):
// '<' push a mark behind the top terminal and shift the input
// '=' shift the input (only for ')' when '(' is the top terminal)
// '>' reduce everything above the last mark to E by one of the rules
// ' ' syntax error
// Each reduction creates a node of the AST, so after the analysis the only E on
// the stack holds the whole expression tree.

/**
 * @brief Groups of terminals, rows and columns of the precedence table
 */
typedef enum {
  PSA_MUL,   // * /
  PSA_ADD,   // + - (binary)
  PSA_REL,   // < <= > >=
  PSA_EQ,    // == !=
  PSA_AND,   // &&
  PSA_OR,    // ||
  PSA_UNARY, // - (unary) !
  PSA_LPAR,  // (
  PSA_RPAR,  // )
  PSA_ID,    // operand: identifier, literal, function call, () or s"..."
  PSA_END,   // $, end of the expression (any other token)
  PSA_COUNT  // number of symbols, size of the table
} PsaSymbol;

// AI code:
// Prompt: "Write this precedence table into code as a two-dimensional array."
// (+ attached screenshot of the table from Excel document)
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

/**
 * @brief Kind of an item on the PSA stack
 */
typedef enum {
  ITEM_TERM, // terminal (operator, parenthesis, operand, $)
  ITEM_MARK, // mark '<', start of the handle
  ITEM_EXPR  // nonterminal E
} PsaItemKind;

/**
 * @brief Item on the PSA stack
 */
typedef struct {
  PsaItemKind kind;
  PsaSymbol sym; // symbol of a terminal
  Operator op;   // operator of an operator terminal
  Node *node;    // AST node of an operand or of E, or NULL
} PsaItem;

/**
 * @brief Allocates a new stack item
 * @param kind Kind of the item
 * @param sym Symbol of a terminal
 * @param op Operator of an operator terminal
 * @param node AST node of an operand or of E, or NULL
 * @return New item
 */
static PsaItem *item_new(PsaItemKind kind, PsaSymbol sym, Operator op,
                         Node *node) {
  PsaItem *item = error_malloc(sizeof *item);
  item->node = node;
  item->op = op;
  item->sym = sym;
  item->kind = kind;
  return item;
}

/**
 * @brief Converts a token to the symbol of the precedence table
 * @param tok Token
 * @param prev_operand True if the previous symbol was an operand or ')',
 *                     decides if '-' is binary or unary
 * @return Symbol, PSA_END for every token that cannot be in an expression
 */
static PsaSymbol token_to_symbol(const token_t *tok, bool prev_operand) {
  switch (tok->type) {
  case TOK_MULTIPLY:
  case TOK_DIVIDE:
    return PSA_MUL;
  case TOK_PLUS:
    return PSA_ADD;
  case TOK_MINUS:
    // after an operand it is a binary minus (a-b), otherwise unary (-a)
    if (prev_operand) {
      return PSA_ADD;
    } else {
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
  case TOK_INTERP_START:
    return PSA_ID;
  default:
    return PSA_END;
  }
}

/**
 * @brief Finds the topmost terminal on the stack, marks and E are skipped
 * @param s PSA stack
 * @return Topmost terminal item, there is always at least $
 */
static PsaItem *top_terminal(Stack *s) {
  StackNode *node = s->top;
  while (node != NULL) {
    PsaItem *item = (PsaItem *)node->data;
    if (item->kind == ITEM_TERM) {
      return item;
    }
    node = node->next;
  }
  return NULL;
}

/**
 * @brief Pushes a mark '<' right behind the topmost terminal
 *
 * If E lies on top of the terminal, the mark goes below E, so E becomes
 * a part of the handle (e.g. $ E + becomes $ < E +).
 *
 * @param s PSA stack
 */
static void push_mark(Stack *s) {
  PsaItem *mark = item_new(ITEM_MARK, PSA_END, OP_PLUS, NULL);
  PsaItem *top = (PsaItem *)s->top->data;

  // the terminal is on top, the mark simply goes on top of it
  if (top->kind == ITEM_TERM) {
    stack_push(s, mark);
    return;
  }

  // find the topmost terminal and insert the mark between it and the E above
  StackNode *prev = s->top;
  StackNode *node = s->top->next;
  while (((PsaItem *)node->data)->kind != ITEM_TERM) {
    prev = node;
    node = node->next;
  }
  StackNode *new_node = error_malloc(sizeof *new_node);
  new_node->data = mark;
  new_node->next = node;
  prev->next = new_node;
  s->size++;
}

/**
 * @brief Reduces the handle (items above the last mark) to E by one rule
 *
 * Creates the AST node of the rule and pushes it as a new E.
 *
 * @param s PSA stack
 * @param line Line for the error message
 * @note Ends the program with error 2 if no rule matches
 */
static void reduce(Stack *s, size_t line) {
  // items are popped from the top, so items[0] is the rightmost one
  PsaItem *items[3];
  size_t n = 0;

  while (true) {
    PsaItem *item = (PsaItem *)stack_pop(s);

    if (item->kind == ITEM_MARK) {
      free(item);
      break;
    } else if (n >= 3) {
      // every rule has at most 3 symbols
      error_exit(ERR_SYNTAX, line, "Syntax error in expression");
    } else {
      items[n] = item;
      n++;
    }
  }

  Node *result = NULL;

  if (n == 1 && items[0]->kind == ITEM_TERM && items[0]->sym == PSA_ID) {
    // rule 16: E -> i
    result = items[0]->node;
  } else if (n == 2 && items[1]->kind == ITEM_TERM &&
             items[1]->sym == PSA_UNARY && items[0]->kind == ITEM_EXPR) {
    // rules 13, 14: E -> -E, E -> !E
    result = ast_new_unop(items[1]->op, items[0]->node);
  } else if (n == 3 && items[2]->kind == ITEM_EXPR &&
             items[1]->kind == ITEM_TERM && items[1]->sym <= PSA_OR &&
             items[0]->kind == ITEM_EXPR) {
    // rules 1-12: E -> E op E
    result = ast_new_binop(items[1]->op, items[2]->node, items[0]->node);
  } else if (n == 3 && items[2]->kind == ITEM_TERM &&
             items[2]->sym == PSA_LPAR && items[1]->kind == ITEM_EXPR &&
             items[0]->kind == ITEM_TERM && items[0]->sym == PSA_RPAR) {
    // rule 15: E -> (E)
    result = items[1]->node;
  } else {
    error_exit(ERR_SYNTAX, line, "No rule matched");
  }

  // the nodes moved into result, only the items are freed
  for (size_t i = 0; i < n; i++) {
    free(items[i]);
  }
  stack_push(s, item_new(ITEM_EXPR, PSA_END, OP_PLUS, result));
}

/**
 * @brief Converts an operator token to the operator of the AST
 * @param tok Token
 * @param sym Symbol of the token, decides if '-' is OP_MINUS or OP_NEG
 * @return Operator, OP_PLUS for tokens that are not operators (not used then)
 */
static Operator token_to_operator(const token_t *tok, PsaSymbol sym) {
  switch (tok->type) {
  case TOK_PLUS:
    return OP_PLUS;
  case TOK_MINUS:
    if (sym == PSA_UNARY) {
      return OP_NEG;
    } else {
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

/**
 * @brief Creates the AST node of an operand (variable or literal)
 * @param tok Operand token
 * @return New node with the line of the token, NULL for other tokens
 */
static Node *make_operand(const token_t *tok) {
  Node *node = NULL;
  Literal lit;
  switch (tok->type) {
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
    lit.value.string_val = tok->value.string; // copied by ast_new_literal
    node = ast_new_literal(lit);
    break;
  case TOK_TRUE:
    lit.type = TYPE_BOOL;
    lit.value.bool_val = true;
    node = ast_new_literal(lit);
    break;
  case TOK_FALSE:
    lit.type = TYPE_BOOL;
    lit.value.bool_val = false;
    node = ast_new_literal(lit);
    break;
  default:
    break;
  }
  if (node != NULL) {
    node->line = tok->line;
  }
  return node;
}

/**
 * @brief Creates a call of a built-in function with one argument
 *
 * Used where a call is made from another syntax: x.toInt -> toInt(x)
 * (VALMEM) and ${e} -> toStr(e) (INTERPOLATEDS). The call has one argument
 * list with one argument, like an ordinary call f(x). For a member (VALMEM)
 * the caller sets arg_list_count to 0, because a member is written without
 * parentheses.
 *
 * @param name Function name, copied into the node
 * @param arg Argument, the call takes the ownership of it
 * @param line Line of the call
 * @return New call node
 */
static Node *make_call1(const char *name, Node *arg, size_t line) {
  Node *call = ast_new_call(name);
  call->line = line;
  node_list_append(&call->data.call.args, arg);
  call->data.call.arg_list_sizes = error_malloc(sizeof(size_t));
  call->data.call.arg_list_sizes[0] = 1;
  call->data.call.arg_list_count = 1;
  return call;
}

/**
 * @brief Frees the processed token and moves to the next one
 *
 * The first token of the expression may come from the parser (first), then
 * the next token is already in current and no new token is read.
 *
 * @param scanner Scanner
 * @param tok Processed token (current or first)
 * @param current Token that receives the next token from the scanner
 * @return Pointer to the next token, always current
 */
static token_t *advance(scanner_t *scanner, token_t *tok, token_t *current) {
  token_free(tok);
  if (tok != current) {
    return current;
  }
  *current = get_next_token(scanner);
  return current;
}

// forward declarations, both functions are defined below psa_parse
static Node *parse_interp(scanner_t *scanner, token_t *current);
static Node *parse_call(scanner_t *scanner, token_t *current, const char *name,
                        size_t line);

/**
 * @brief Main loop of the precedence analysis
 *
 * Besides the operators from the precedence table it also handles members
 * after an operand (VALMEM, x.toInt -> toInt(x)) and interpolated strings
 * (INTERPOLATEDS), both become one operand i.
 *
 * @param scanner Scanner
 * @param current Current token, after the call the first token after the
 *                expression
 * @param first Token already read by the parser, or NULL
 * @param in_call True when parsing an argument of a function call, then
 *                ')' at the top level also ends the expression
 * @return Root node of the expression tree
 * @note Ends the program with error 2 on a syntax error
 */
static Node *psa_parse(scanner_t *scanner, token_t *current, token_t *first,
                       bool in_call) {
  Stack *s = stack_init();
  token_t *tok = (first != NULL) ? first : current;
  stack_push(s, item_new(ITEM_TERM, PSA_END, OP_PLUS, NULL)); // $
  bool prev_operand = false; // true after an operand or ')'

  while (true) {
    // VALMEM: '.' after an operand, e.g. x.toInt -> toInt(x)
    // '.' binds stronger than every operator, so it is applied right away
    // to the operand on top of the stack
    if (tok->type == TOK_DOT && prev_operand) {
      PsaItem *item = (PsaItem *)s->top->data;

      // (a + b).toInt: first reduce ( E ) to E, then the member goes to E
      if (item->kind == ITEM_TERM && item->sym == PSA_RPAR) {
        reduce(s, tok->line);
        item = (PsaItem *)s->top->data;
      }

      size_t line = tok->line;
      tok = advance(scanner, tok, current); // skip '.'

      if (tok->type != TOK_IDENTIFIER) {
        error_exit(ERR_SYNTAX, tok->line, "Expected member name after '.'");
      }

      // the member is turned into a call of the built-in function
      const char *builtin = NULL;
      if (strcmp(tok->value.string, "toString") == 0) {
        builtin = "toStr";
      } else if (strcmp(tok->value.string, "toInt") == 0) {
        builtin = "toInt";
      } else if (strcmp(tok->value.string, "length") == 0) {
        builtin = "strLength";
      } else if (strcmp(tok->value.string, "floor") == 0) {
        builtin = "$floor";
      } else {
        error_exit(ERR_SEM_UNDEFINED, tok->line, "Unknown member '%s'",
                   tok->value.string);
      }

      // the operand becomes the argument, e.g. x -> toInt(x)
      item->node = make_call1(builtin, item->node, line);
      // a member has no argument list, it is written without ()
      item->node->data.call.arg_list_count = 0;
      tok = advance(scanner, tok, current); // skip the member name
      continue; // another '.' may follow: x.floor.toInt
    }
    PsaSymbol in = token_to_symbol(tok, prev_operand);
    PsaItem *top = top_terminal(s);

    // end: only $ and E are on the stack and the input cannot continue
    // in a call argument also ')' ends it, it closes the call (e.g. f(a) )
    if (top->sym == PSA_END && (in == PSA_END || (in_call && in == PSA_RPAR))) {
      break;
    }

    char action = psa_table[top->sym][in];
    switch (action) {
    case '<':
      // after the mark the input is shifted in the same way as in '='
      push_mark(s);
      // fall through
    case '=': {
      Node *node = NULL;

      // identifier: a variable, or a function call if '(' follows
      if (in == PSA_ID && tok->type == TOK_IDENTIFIER) {
        // copy the name, advance frees the token
        char *name = error_strdup(tok->value.string);
        size_t line = tok->line;
        tok = advance(scanner, tok, current);
        if (tok->type == TOK_L_PTHESIS) {
          node = parse_call(scanner, tok, name, line);
        } else {
          node = ast_new_var(name);
          node->line = line;
        }
        free(name);
        // the whole call is one operand i
        stack_push(s, item_new(ITEM_TERM, PSA_ID, OP_PLUS, node));
        prev_operand = true;
        break; // the token was already advanced
      }

      // interpolated string s"...": the whole string is one operand i
      if (in == PSA_ID && tok->type == TOK_INTERP_START) {
        node = parse_interp(scanner, current);
        stack_push(s, item_new(ITEM_TERM, PSA_ID, OP_PLUS, node));
        prev_operand = true;
        break; // the token was already advanced
      }

      // '(' immediately followed by ')' is the Unit literal, an operand
      if (in == PSA_LPAR) {
        size_t line = tok->line;
        tok = advance(scanner, tok, current);
        if (tok->type == TOK_R_PTHESIS) {
          Literal lit = {0};
          lit.type = TYPE_UNIT;
          Node *unit = ast_new_literal(lit);
          unit->line = line;
          tok = advance(scanner, tok, current);
          stack_push(s, item_new(ITEM_TERM, PSA_ID, OP_PLUS, unit));
          prev_operand = true;
          break;
        }
        // an ordinary left parenthesis
        stack_push(s, item_new(ITEM_TERM, PSA_LPAR, OP_PLUS, NULL));
        prev_operand = false;
        break; // the token was already advanced
      }

      // literal, operator or ')'
      if (in == PSA_ID) {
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
      // empty cell of the table
      error_exit(ERR_SYNTAX, tok->line, "Syntax error in expression");
    }
  }
  // the stack is $ E, if E is missing the expression was empty
  PsaItem *e = (PsaItem *)stack_pop(s);
  if (e->kind != ITEM_EXPR) {
    error_exit(ERR_SYNTAX, tok->line, "Expected expression");
  }
  Node *result = e->node;
  free(e);
  free(stack_pop(s)); // $
  stack_free(s);
  return result;
}

Node *parse_expression(scanner_t *scanner, token_t *current, token_t *first) {
  return psa_parse(scanner, current, first, false);
}

/**
 * @brief Parses a function call, current is '(' after the function name
 *
 * Each argument is parsed by a recursive call of psa_parse, which stops
 * at ',' or at ')' of the call. More argument lists may follow each other
 * (PARAMLISTS, e.g. add(1)(2)), the arguments of all lists are stored in one
 * array and arg_list_sizes keeps the number of arguments in each list.
 * A trailing comma is allowed only if ')' is on a later line.
 *
 * @param scanner Scanner
 * @param current Current token ('('), after the call the token after the
 *                last ')'
 * @param name Function name, copied into the node
 * @param line Line of the function name
 * @return Call node with all arguments
 * @note Ends the program with error 2 on a syntax error
 */
static Node *parse_call(scanner_t *scanner, token_t *current, const char *name,
                        size_t line) {
  Node *call = ast_new_call(name);
  call->line = line;

  // one pass of the loop is one argument list, e.g. add(1)(2,3) has two
  do {
    // skip "("
    advance(scanner, current, current);
    size_t count = 0; // number of arguments in this list

    // arguments separated by ',' ended by ')', an empty list is foo()
    if (current->type != TOK_R_PTHESIS) {
      while (true) {
        Node *arg = psa_parse(scanner, current, NULL, true);
        node_list_append(&call->data.call.args, arg);
        count++;

        if (current->type == TOK_COMMA) {
          size_t comma_line = current->line;
          advance(scanner, current, current); // next argument
          // trailing comma: allowed only if ')' is on a later line
          if (current->type == TOK_R_PTHESIS) {
            if (current->line == comma_line) {
              error_exit(ERR_SYNTAX, current->line,
                         "Trailing comma must be followed by a new line");
            }
            break;
          }
        } else if (current->type == TOK_R_PTHESIS) {
          break; // end of the list, ')' is skipped below
        } else {
          error_exit(ERR_SYNTAX, current->line, "Expected ',' or ')' in call");
        }
      }
    }

    // skip ")"
    advance(scanner, current, current);

    // remember the size of the list
    size_t n = call->data.call.arg_list_count;
    call->data.call.arg_list_sizes =
        error_realloc(call->data.call.arg_list_sizes, (n + 1) * sizeof(size_t));
    call->data.call.arg_list_sizes[n] = count;
    call->data.call.arg_list_count = n + 1;

    // another '(' right after ')' starts the next list (PARAMLISTS)
  } while (current->type == TOK_L_PTHESIS);

  return call;
}

/**
 * @brief Parses an interpolated string s"..." (INTERPOLATEDS)
 *
 * The scanner splits the string into tokens: TOK_INTERP_START, then text parts
 * (TOK_INTERP_PART) and the embedded expressions between them, and
 * TOK_INTERP_END. The string is turned into a concatenation, each expression
 * is converted by toStr:
 *   s"a${x}b"  ->  "a" + toStr(x) + "b"
 * Empty text parts are skipped, only the first part is always used, so the
 * result is a String even if the string starts with an expression.
 *
 * @param scanner Scanner
 * @param current Current token (TOK_INTERP_START), after the call the token
 *                after TOK_INTERP_END
 * @return Expression tree of the concatenation
 * @note Ends the program with error 2 if a text part is missing
 */
static Node *parse_interp(scanner_t *scanner, token_t *current) {
  size_t line = current->line;
  advance(scanner, current, current); // skip TOK_INTERP_START

  // the first text part, it may be empty ("")
  if (current->type != TOK_INTERP_PART) {
    error_exit(ERR_SYNTAX, current->line, "Expected string part");
  }
  Literal lit = {0};
  lit.type = TYPE_STRING;
  lit.value.string_val = current->value.string; // copied by ast_new_literal
  Node *result = ast_new_literal(lit);
  result->line = line;
  advance(scanner, current, current);

  // pairs of an embedded expression and the text part after it
  while (current->type != TOK_INTERP_END) {
    // the expression ends at the next TOK_INTERP_PART (it is PSA_END)
    Node *e = psa_parse(scanner, current, NULL, false);

    // result = result + toStr(e)
    Node *call = make_call1("toStr", e, line);
    result = ast_new_binop(OP_PLUS, result, call);

    // every expression is followed by a text part, maybe an empty one
    if (current->type != TOK_INTERP_PART) {
      error_exit(ERR_SYNTAX, current->line, "Expected string part");
    }

    // result = result + "text", an empty part is not added
    if (current->value.string[0] != '\0') {
      Literal part = {0};
      part.type = TYPE_STRING;
      part.value.string_val = current->value.string;
      Node *part_node = ast_new_literal(part);
      part_node->line = line;
      result = ast_new_binop(OP_PLUS, result, part_node);
    }
    advance(scanner, current, current);
  }
  advance(scanner, current, current); // skip TOK_INTERP_END
  return result;
}