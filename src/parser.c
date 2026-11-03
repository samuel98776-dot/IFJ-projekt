// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: parser.c
//
// Authors:
//	Anton Kučík (xkucika00)

#include "parser.h"
#include "error.h"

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
static void function_list(void);
static void function_definition(void);
static void parameters(void);
static void annotation(void);
static void optional_eol(void);
static void fnc_body(void);
static void type(void);
static void return_type(void);
static void if_construct(void);
static void while_construct(void);
static void block(void);
static void statement(void);
static void statement_list(void);
static void simple_statement(void);
static void simple_line(void);
static void rest_after_identifier(void);
static void expression_or_call(void);
static void arguments(void);
static void argument(void);
static void optional_type(void);
static void expression(void);
static void expression_rest(void);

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

static void function_list(void) {

  while (token.type == TOK_MAIN_ANNOTATION || token.type == TOK_DEF) {
    function_definition();
  }
}

static void function_definition(void) {

  annotation();
  expected_type(TOK_DEF, "'def'");
  expected_type(TOK_IDENTIFIER, "meno funkcie");
  expected_type(TOK_L_PTHESIS, "'('");
  parameters();
  expected_type(TOK_R_PTHESIS, "')'");
  return_type();
  expected_type(TOK_ASSIGN, "'='");
  fnc_body();
}

static void annotation(void) {

  if (token.type == TOK_MAIN_ANNOTATION) {
    advance();
    optional_eol();
  }
  return;
}

static void optional_eol(void) {

  if (token.type == TOK_EOL) {
    advance();
  }
  return;
}

static void return_type(void) {

  if (token.type == TOK_COLON) {
    advance();
    type();
  }
  return;
}

static void type(void) {

  if (token.type == TOK_INT || token.type == TOK_DOUBLE ||
      token.type == TOK_STRING || token.type == TOK_UNIT) {
    advance();
  } else {
    error_exit(ERR_SYNTAX, (int)token.line, "bol ocakavany typ");
  }
}

static void parameters(void) {

  if (token.type == TOK_R_PTHESIS) {
    return;
  } else {
    while (token.type != TOK_R_PTHESIS) {
      expected_type(TOK_IDENTIFIER, "meno parametra");
      expected_type(TOK_COLON, "':'");
      type();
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

static void fnc_body(void) {

  if (token.type == TOK_EOL) {
    advance();
    block();
    return;
  }
  expression_or_call();
  expected_type(TOK_EOL, "Koniec riadku za telom funkcie");
}

static void block(void) {

  expected_type(TOK_INDENT, "odsadenie bloku");
  statement_list();
  expected_type(TOK_DEDENT, "koniec bloku");
}

static void statement_list(void) {

  do {
    statement();
  } while (token.type != TOK_DEDENT);
}

static void statement(void) {
  if (token.type == TOK_IF) {
    if_construct();
  } else if (token.type == TOK_WHILE) {
    while_construct();
  } else {
    simple_line();
  }
}

static void simple_line(void) {

  simple_statement();
  while (token.type == TOK_SEMICOLON) {
    advance();
    simple_statement();
  }
  expected_type(TOK_EOL, "koniec riadku");
}

static void simple_statement(void) {

  if (token.type == TOK_VAL || token.type == TOK_VAR) {
    advance();
    expected_type(TOK_IDENTIFIER, "meno premennej");
    optional_type();
    expected_type(TOK_ASSIGN, "'='");
    expression_or_call();
  } else if (token.type == TOK_RETURN) {
    advance();
    if (token.type == TOK_EOL || token.type == TOK_SEMICOLON) {
      return;
    } else {
      expression_or_call();
    }
  } else if (token.type == TOK_IDENTIFIER) {
    advance();
    rest_after_identifier();
  } else {
    expression();
  }
}

static void rest_after_identifier(void) {

  if (token.type == TOK_ASSIGN) {
    advance();
    expression_or_call();

  } else if (token.type == TOK_L_PTHESIS) {
    advance();
    arguments();
    expected_type(TOK_R_PTHESIS, "')'");
  } else {
    expression_rest();
  }
}

static void expression_or_call(void) {
  if (token.type == TOK_IDENTIFIER) {
    advance();
    if (token.type == TOK_L_PTHESIS) {
      advance();
      arguments();
      expected_type(TOK_R_PTHESIS, "')'");
      return;
    }
    expression_rest();
    return;
  }
  expression();
}

static void arguments(void) {
  if (token.type == TOK_R_PTHESIS) {
    return;
  } else {
    while (token.type != TOK_R_PTHESIS) {
      argument();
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

static void argument(void) {
  if (token.type == TOK_IDENTIFIER || token.type == TOK_WHOLE_NUM ||
      token.type == TOK_DECIMAL_NUM || token.type == TOK_STRING_LIT) {
    advance();
  } else if (token.type == TOK_L_PTHESIS) {
    advance();
    expected_type(TOK_R_PTHESIS, "')'");
  } else {
    error_exit(ERR_SYNTAX, (int)token.line, "ocakaval sa argument");
  }
}

static void optional_type(void) {

  if (token.type == TOK_COLON) {
    advance();
    type();
  }
  return;
}

static void if_construct(void) {

  expected_type(TOK_IF, "'if'");
  expression();
  expected_type(TOK_THEN, "'then'");
  expected_type(TOK_EOL, "koniec riadku za 'then'");
  block();
  expected_type(TOK_ELSE, "'else'");
  expected_type(TOK_EOL, "koniec riadku za 'else'");
  block();
}

static void while_construct(void) {
  expected_type(TOK_WHILE, "'while'");
  expression();
  expected_type(TOK_DO, "'do'");
  expected_type(TOK_EOL, "koniec riadku za 'do'");
  block();
}

static void expression(void) {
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
}

static void expression_rest(void) {
  while (token.type != TOK_EOL && token.type != TOK_SEMICOLON &&
         token.type != TOK_THEN && token.type != TOK_DO &&
         token.type != TOK_EOF) {
    advance();
  }
}

void parse_program(scanner_t *scanner) {

  scan = scanner;
  token = get_next_token(scan);

  prolog();
  function_list();

  expected_type(TOK_EOF, "koniec suboru");
}