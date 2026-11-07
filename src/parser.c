// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: parser.c
//
// Authors:
//	Anton Kučík (xkucika00)

#include "parser.h"
#include "ast.h"
#include "error.h"
#include <stdlib.h>
#include <string.h>

static scanner_t *scan = NULL;
static token_t token;

// sets current string free and moves onto next one
static void advance(void) {
  token_free(&token);
  token = get_next_token(scan);
}

// checks if token is of the right type
static void expected_type(TokenType type, const char *constant) {
  if (token.type != type) {
    error_exit(ERR_SYNTAX, (int)token.line, "Ocakavane bolo %s", constant);
  }
  advance();
}

// --------------Grammar rules -------------------

static void prolog(void);
static void function_list(Node *program);
static Node *function_definition(void);
static void parameters(Param **params, size_t *count);
static bool annotation(void);
static void optional_eol(void);
static Node *fnc_body(void);
static DataType type(void);
static DataType return_type(void);
static Node *if_construct(void);
static Node *while_construct(void);
static Node *block(void);
static void statement(Node *block_);
static void statement_list(Node *block_);
static Node *simple_statement(void);
static void simple_line(Node *block_);
static Node *rest_after_identifier(const char *name, size_t line);
static Node *expression_or_call(void);
static void arguments(Node *call);
static Node *argument(void);
static DataType optional_type(void);
static Node *expression(void);
static Node *expression_rest(Node *first);

// FUNCTIONS

static void prolog(void) {

  expected_type(TOK_IMPORT, "import");

  if (token.type != TOK_IDENTIFIER ||
      strcmp(token.value.string, "ifj26") != 0) {
    error_exit(ERR_SYNTAX, (int)token.line,
               "prolog musi mat tvar 'import ifj26.*'");
  }
  advance();

  expected_type(TOK_DOT, "'.'");
  expected_type(TOK_MULTIPLY, "'*'");
  expected_type(TOK_EOL, "'koniec riadku za prologom'");
}

static void function_list(Node *program) {

  while (token.type == TOK_MAIN_ANNOTATION || token.type == TOK_DEF) {
    node_list_append(&program->data.program.functions, function_definition());
  }
}

static Node *function_definition(void) {

  size_t line = token.line;
  bool is_main = annotation();
  expected_type(TOK_DEF, "'def'");
  if (token.type != TOK_IDENTIFIER) {
    error_exit(ERR_SYNTAX, (int)token.line, "Ocakavane bolo meno funkcie");
  }
  char *name = error_strdup(token.value.string);
  advance();
  expected_type(TOK_L_PTHESIS, "'('");
  Param *params = NULL;
  size_t param_count = 0;
  parameters(&params, &param_count);
  expected_type(TOK_R_PTHESIS, "')'");
  DataType return_ = return_type();
  expected_type(TOK_ASSIGN, "'='");
  Node *body = fnc_body();
  Node *node =
      ast_new_func_def(name, params, param_count, return_, is_main, body);
  node->line = line;
  free(name);
  return node;
}

static void optional_eol(void) {

  if (token.type == TOK_EOL) {
    advance();
  }
  return;
}

static void parameters(Param **params, size_t *count) {

  Param *arr = NULL;
  size_t n = 0;
  size_t cap = 0;
  if (token.type == TOK_R_PTHESIS) {
    return;
  } else {
    while (token.type != TOK_R_PTHESIS) {
      if (token.type != TOK_IDENTIFIER) {
        error_exit(ERR_SYNTAX, (int)token.line,
                   "Ocakavane bolo meno parametra");
      }
      char *pname = error_strdup(token.value.string);
      advance();
      expected_type(TOK_COLON, "':'");
      DataType ptype = type();
      if (n == cap) {
        cap = (cap == 0) ? 4 : cap * 2;
        arr = error_realloc(arr, cap * sizeof *arr);
      }
      arr[n].name = pname;
      arr[n].type = ptype;
      n++;
      if (token.type != TOK_COMMA) {
        break;
      } else {
        advance();
        if (token.type == TOK_R_PTHESIS) {
          break;
        }
      }
    }
  }
  *params = arr;
  *count = n;
}

static Node *fnc_body(void) {

  if (token.type == TOK_EOL) {
    advance();
    return block();
  }
  Node *body = expression_or_call();
  expected_type(TOK_EOL, "Koniec riadku za telom funkcie");
  return body;
}

static Node *block(void) {
  size_t line = token.line;
  expected_type(TOK_INDENT, "odsadenie bloku");
  Node *block_ = ast_new_block();
  block_->line = line;
  statement_list(block_);
  expected_type(TOK_DEDENT, "koniec bloku");
  return block_;
}

static void statement_list(Node *block_) {

  do {
    statement(block_);
  } while (token.type != TOK_DEDENT);
}

static void statement(Node *block_) {
  if (token.type == TOK_IF) {
    node_list_append(&block_->data.block.statements, if_construct());
  } else if (token.type == TOK_WHILE) {
    node_list_append(&block_->data.block.statements, while_construct());
  } else {
    simple_line(block_);
  }
}

static void simple_line(Node *block_) {

  node_list_append(&block_->data.block.statements, simple_statement());
  while (token.type == TOK_SEMICOLON) {
    advance();
    node_list_append(&block_->data.block.statements, simple_statement());
  }
  expected_type(TOK_EOL, "koniec riadku");
}

static Node *simple_statement(void) {

  size_t line = token.line;

  if (token.type == TOK_VAL || token.type == TOK_VAR) {
    bool is_mutable = (token.type == TOK_VAR);
    advance();

    if (token.type != TOK_IDENTIFIER) {
      error_exit(ERR_SYNTAX, (int)token.line, "Ocakavane bolo meno premennej");
    }

    char *name = error_strdup(token.value.string);
    advance();
    DataType declared = optional_type();
    expected_type(TOK_ASSIGN, "'='");
    Node *init = expression_or_call();
    Node *node = ast_new_var_def(name, is_mutable, declared, init);
    free(name);
    node->line = line;
    return node;

  } else if (token.type == TOK_RETURN) {
    advance();
    Node *value = NULL;
    if (token.type != TOK_EOL && token.type != TOK_SEMICOLON) {
      value = expression_or_call();
    }
    Node *node = ast_new_return(value);
    node->line = line;
    return node;

  } else if (token.type == TOK_IDENTIFIER) {
    char *name = error_strdup(token.value.string);
    advance();
    Node *node = rest_after_identifier(name, line);
    free(name);
    return node;
  } else {
    Node *node = ast_new_expr_stmt(expression());
    node->line = line;
    return node;
  }
}

static Node *rest_after_identifier(const char *name, size_t line) {

  if (token.type == TOK_ASSIGN) {
    advance();
    Node *value = expression_or_call();
    Node *node = ast_new_assign(name, value);
    node->line = line;
    return node;

  } else if (token.type == TOK_L_PTHESIS) {
    advance();
    Node *call = ast_new_call(name);
    call->line = line;
    arguments(call);
    expected_type(TOK_R_PTHESIS, "')'");
    Node *node = ast_new_expr_stmt(call);
    node->line = line;
    return node;
  } else {
    Node *first = ast_new_var(name);
    first->line = line;
    Node *node = ast_new_expr_stmt(expression_rest(first));
    node->line = line;
    return node;
  }
}

static Node *expression_or_call(void) {
  if (token.type == TOK_IDENTIFIER) {
    size_t line = token.line;
    char *name = error_strdup(token.value.string);
    advance();
    if (token.type == TOK_L_PTHESIS) {
      advance();
      Node *call = ast_new_call(name);
      call->line = line;
      free(name);
      arguments(call);
      expected_type(TOK_R_PTHESIS, "')'");
      return call;
    }
    Node *first = ast_new_var(name);
    first->line = line;
    free(name);
    return expression_rest(first);
  }
  return expression();
}

static void arguments(Node *call) {
  if (token.type == TOK_R_PTHESIS) {
    return;
  } else {
    while (token.type != TOK_R_PTHESIS) {
      node_list_append(&call->data.call.args, argument());
      if (token.type != TOK_COMMA) {
        break;
      } else {
        advance();
        if (token.type == TOK_R_PTHESIS) {
          break;
        }
      }
    }
  }
}

static Node *argument(void) {

  size_t line = token.line;
  Node *node;

  if (token.type == TOK_IDENTIFIER) {
    node = ast_new_var(token.value.string);
    advance();
  } else if (token.type == TOK_WHOLE_NUM) {
    Literal lit = {.type = TYPE_INT, .value.int_val = token.value.whole_num};
    node = ast_new_literal(lit);
    advance();
  } else if (token.type == TOK_DECIMAL_NUM) {
    Literal lit = {.type = TYPE_DOUBLE,
                   .value.double_val = token.value.decimal_num};
    node = ast_new_literal(lit);
    advance();
  } else if (token.type == TOK_STRING_LIT) {
    Literal lit = {.type = TYPE_STRING, .value.string_val = token.value.string};
    node = ast_new_literal(lit);
    advance();
  } else if (token.type == TOK_L_PTHESIS) {
    advance();
    expected_type(TOK_R_PTHESIS, "')'");
    Literal lit = {.type = TYPE_UNIT};
    node = ast_new_literal(lit);
  } else {
    error_exit(ERR_SYNTAX, (int)token.line, "ocakaval sa argument");
  }
  node->line = line;
  return node;
}

static Node *if_construct(void) {
  size_t line = token.line;
  expected_type(TOK_IF, "'if'");
  Node *cond = expression();
  expected_type(TOK_THEN, "'then'");
  expected_type(TOK_EOL, "koniec riadku za then");
  Node *then_block = block();
  expected_type(TOK_ELSE, "'else'");
  expected_type(TOK_EOL, "koniec riadku za else");
  Node *else_block = block();
  Node *node = ast_new_if(cond, then_block, else_block);
  node->line = line;
  return node;
}

static Node *while_construct(void) {
  size_t line = token.line;
  expected_type(TOK_WHILE, "'while'");
  Node *cond = expression();
  expected_type(TOK_DO, "'do'");
  expected_type(TOK_EOL, "koniec riadku za do");
  Node *body = block();
  Node *node = ast_new_while(cond, body);
  node->line = line;
  return node;
}

static Node *expression(void) {
  if (token.type == TOK_IDENTIFIER || token.type == TOK_WHOLE_NUM ||
      token.type == TOK_DECIMAL_NUM || token.type == TOK_STRING_LIT ||
      token.type == TOK_L_PTHESIS || token.type == TOK_PLUS ||
      token.type == TOK_MINUS) {
    while (token.type != TOK_EOL && token.type != TOK_SEMICOLON &&
           token.type != TOK_THEN && token.type != TOK_DO &&
           token.type != TOK_EOF) {
      advance();
    }

  } else {
    error_exit(ERR_SYNTAX, (int)token.line, "bol ocakavany vyraz");
  }

  return NULL;
}

static Node *expression_rest(Node *first) {
  while (token.type != TOK_EOL && token.type != TOK_SEMICOLON &&
         token.type != TOK_THEN && token.type != TOK_DO &&
         token.type != TOK_EOF) {
    advance();
  }
  return first;
}

void parse_program(scanner_t *scanner, Node **root) {

  scan = scanner;
  token = get_next_token(scan);
  Node *program = ast_new_program();
  program->line = token.line;
  *root = program;
  prolog();
  function_list(program);

  expected_type(TOK_EOF, "koniec suboru");
}

static DataType type(void) {
  if (token.type == TOK_INT) {
    advance();
    return TYPE_INT;
  } else if (token.type == TOK_DOUBLE) {
    advance();
    return TYPE_DOUBLE;
  } else if (token.type == TOK_STRING) {
    advance();
    return TYPE_STRING;
  } else if (token.type == TOK_UNIT) {
    advance();
    return TYPE_UNIT;
  } else {
    error_exit(ERR_SYNTAX, (int)token.line, "bol ocakavany datovy typ");
  }
}

static DataType return_type(void) {
  if (token.type == TOK_COLON) {
    advance();
    return type();
  } else {
    return TYPE_UNKNOWN;
  }
}

static DataType optional_type(void) {
  if (token.type == TOK_COLON) {
    advance();
    return type();
  } else {
    return TYPE_UNKNOWN;
  }
}

static bool annotation(void) {
  if (token.type == TOK_MAIN_ANNOTATION) {
    advance();
    optional_eol();
    return true;
  } else {
    return false;
  }
}
