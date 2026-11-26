// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: parser.c
//
// Authors:
//	Anton Kučík (xkucika00)

#include "parser.h"
#include "ast.h"
#include "error.h"
#include "expression.h"
#include <stdlib.h>
#include <string.h>

/** Scanner we read tokens from. */
static scanner_t *scan = NULL;

/** Current token (LL(1) needs only one). */
static token_t token;

/**
 * @brief Frees the current token and loads the next one
 */
static void advance(void) {
  token_free(&token);
  token = get_next_token(scan);
}

/**
 * @brief Checks the token type and moves on, otherwise error 2
 * @param type     wanted token type
 * @param constant text for the error message
 */
static void expected_type(TokenType type, const char *constant) {
  if (token.type != type) {
    error_exit(ERR_SYNTAX, (int)token.line, "Expected %s", constant);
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
static DataType optional_type(void);
static Node *expression(void);
static Node *expression_rest(token_t *first);

// FUNCTIONS

/**
 * @brief Checks the prologue 'import ifj26.*'
 *
 * <prolog> -> TOK_IMPORT TOK_IDENTIFIER TOK_DOT TOK_MULTIPLY TOK_EOL
 */
static void prolog(void) {

  expected_type(TOK_IMPORT, "import");

  if (token.type != TOK_IDENTIFIER ||
      strcmp(token.value.string, "ifj26") != 0) {
    error_exit(ERR_SYNTAX, (int)token.line,
               "Prologue must be 'import ifj26.*'");
  }
  advance();

  expected_type(TOK_DOT, "'.'");
  expected_type(TOK_MULTIPLY, "'*'");
  expected_type(TOK_EOL, "end of line after the prologue");
}

/**
 * @brief Reads all functions and adds them to the program
 *
 * <zoznam-funkcii> -> <def-funkcie> <zoznam-funkcii>
 * <zoznam-funkcii> -> eps
 * @param program program node
 */
static void function_list(Node *program) {

  while (token.type == TOK_MAIN_ANNOTATION || token.type == TOK_DEF) {
    node_list_append(&program->data.program.functions, function_definition());
  }
}

/**
 * @brief Reads one function definition
 *
 * <def-funkcie>        -> <anotacia> TOK_DEF TOK_IDENTIFIER
 *                         <zoznamy-parametrov> <navratovy-typ>
 *                         TOK_ASSIGN <telo-funkcie>
 * <zoznamy-parametrov> -> TOK_L_PTHESIS <parametre> TOK_R_PTHESIS
 *                         <zoznamy-parametrov>
 * <zoznamy-parametrov> -> eps
 * @return node of the function
 */
static Node *function_definition(void) {

  size_t line = token.line;
  bool is_main = annotation();
  expected_type(TOK_DEF, "'def'");
  if (token.type != TOK_IDENTIFIER) {
    error_exit(ERR_SYNTAX, (int)token.line, "Expected function name");
  }
  char *name = error_strdup(token.value.string);
  advance();
  Param *params = NULL;
  size_t param_count = 0;
  size_t *list_sizes = NULL;
  size_t list_count = 0;
  while (token.type == TOK_L_PTHESIS) {
    advance();
    size_t before = param_count;
    parameters(&params, &param_count);
    expected_type(TOK_R_PTHESIS, "')'");
    list_sizes =
        error_realloc(list_sizes, (list_count + 1) * sizeof *list_sizes);
    list_sizes[list_count] = param_count - before;
    list_count++;
  }
  DataType return_ = return_type();
  expected_type(TOK_ASSIGN, "'='");
  Node *body = fnc_body();
  Node *node =
      ast_new_func_def(name, params, param_count, return_, is_main, body);
  node->line = line;
  node->data.func_def.list_sizes = list_sizes;
  node->data.func_def.list_count = list_count;
  free(name);
  return node;
}

/**
 * @brief Skips an end of line if there is one
 *
 * <volitelny-eol> -> TOK_EOL
 * <volitelny-eol> -> eps
 */
static void optional_eol(void) {

  if (token.type == TOK_EOL) {
    advance();
  }
  return;
}

/**
 * @brief Reads the parameters of a function
 *
 * <parametre>         -> <parameter> <dalsie-parametre>
 * <parametre>         -> eps
 * <parameter>         -> TOK_IDENTIFIER TOK_COLON <typ>
 * <dalsie-parametre>  -> TOK_COMMA <koniec-parametrov>
 * <dalsie-parametre>  -> eps
 * <koniec-parametrov> -> <parameter> <dalsie-parametre>
 * <koniec-parametrov> -> eps
 * @param params array of parameters, new ones are added to end
 * @param count  number of parameters in the array
 */
static void parameters(Param **params, size_t *count) {

  Param *arr = *params;
  size_t n = *count;
  size_t cap = n;
  if (token.type == TOK_R_PTHESIS) {
    return;
  } else {
    while (token.type != TOK_R_PTHESIS) {
      if (token.type != TOK_IDENTIFIER) {
        error_exit(ERR_SYNTAX, (int)token.line, "Expected parameter name");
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
        size_t comma_line = token.line;
        advance();
        if (token.type == TOK_R_PTHESIS) {
          if (token.line == comma_line) {
            error_exit(ERR_SYNTAX, (int)token.line,
                       "Trailing comma must be followed by a new line");
          }
          break;
        }
      }
    }
  }
  *params = arr;
  *count = n;
}

/**
 * @brief Reads the body of a function
 *
 * <telo-funkcie> -> TOK_EOL <blok>
 * <telo-funkcie> -> <vyraz> <volitelna-bodkociarka> TOK_EOL
 * <volitelna-bodkociarka> -> TOK_SEMICOLON
 * <volitelna-bodkociarka> -> eps
 * @return block, or expression for a one-line body
 */
static Node *fnc_body(void) {

  if (token.type == TOK_EOL) {
    advance();
    return block();
  }
  Node *body = expression();
  // like a statement, a one-line body may end with ';'
  if (token.type == TOK_SEMICOLON) {
    advance();
  }
  expected_type(TOK_EOL, "end of line after function body");
  return body;
}

/**
 * @brief Reads an indented block
 *
 * <blok> -> TOK_INDENT <zoznam-prikazov> TOK_DEDENT
 * @return block node with its statements
 */
static Node *block(void) {
  size_t line = token.line;
  expected_type(TOK_INDENT, "indented block");
  Node *block_ = ast_new_block();
  block_->line = line;
  statement_list(block_);
  expected_type(TOK_DEDENT, "end of block");
  return block_;
}

/**
 * @brief Reads statements until the block ends
 *
 * <zoznam-prikazov> -> <prikaz> <dalsie-prikazy>
 * <dalsie-prikazy>  -> <prikaz> <dalsie-prikazy>
 * <dalsie-prikazy>  -> eps
 * @param block_ block we add the statements to
 */
static void statement_list(Node *block_) {

  do {
    statement(block_);
  } while (token.type != TOK_DEDENT);
}

/**
 * @brief Reads one statement (if, while or a simple line)
 *
 * <prikaz> -> <jednoduchy-riadok>
 * <prikaz> -> <if>
 * <prikaz> -> <while>
 * @param block_ block we add the statement to
 */
static void statement(Node *block_) {
  if (token.type == TOK_IF) {
    node_list_append(&block_->data.block.statements, if_construct());
  } else if (token.type == TOK_WHILE) {
    node_list_append(&block_->data.block.statements, while_construct());
  } else {
    simple_line(block_);
  }
}

/**
 * @brief Reads one line of simple statements separated by ';'
 *
 * <jednoduchy-riadok> -> <jednoduchy-prikaz> <dalsie-na-riadku> TOK_EOL
 * <dalsie-na-riadku>  -> TOK_SEMICOLON <za-bodkociarkou>
 * <dalsie-na-riadku>  -> eps
 * <za-bodkociarkou>   -> <jednoduchy-prikaz> <dalsie-na-riadku>
 * <za-bodkociarkou>   -> eps
 * @param block_ block we add the statements to
 */
static void simple_line(Node *block_) {

  node_list_append(&block_->data.block.statements, simple_statement());
  while (token.type == TOK_SEMICOLON) {
    advance();
    // ';' at the end of the line only ends the last statement
    if (token.type == TOK_EOL) {
      break;
    }
    node_list_append(&block_->data.block.statements, simple_statement());
  }
  expected_type(TOK_EOL, "end of line");
}

/**
 * @brief Reads one simple statement
 *
 * <jednoduchy-prikaz> -> TOK_VAL TOK_IDENTIFIER <volitelny-typ>
 *                        TOK_ASSIGN <vyraz>
 * <jednoduchy-prikaz> -> TOK_VAR TOK_IDENTIFIER <volitelny-typ>
 *                        TOK_ASSIGN <vyraz>
 * <jednoduchy-prikaz> -> TOK_RETURN <volitelna-hodnota>
 * <jednoduchy-prikaz> -> TOK_IDENTIFIER <zvysok-po-id>
 * <jednoduchy-prikaz> -> <vyraz-bez-id>
 * <volitelna-hodnota> -> <vyraz>
 * <volitelna-hodnota> -> eps
 * @return node of the statement
 */
static Node *simple_statement(void) {

  size_t line = token.line;

  if (token.type == TOK_VAL || token.type == TOK_VAR) {
    bool is_mutable = (token.type == TOK_VAR);
    advance();

    if (token.type != TOK_IDENTIFIER) {
      error_exit(ERR_SYNTAX, (int)token.line, "Expected variable name");
    }

    char *name = error_strdup(token.value.string);
    advance();
    DataType declared = optional_type();
    expected_type(TOK_ASSIGN, "'='");
    Node *init = expression();
    Node *node = ast_new_var_def(name, is_mutable, declared, init);
    free(name);
    node->line = line;
    return node;

  } else if (token.type == TOK_RETURN) {
    advance();
    Node *value = NULL;
    if (token.type != TOK_EOL && token.type != TOK_SEMICOLON) {
      value = expression();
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
  } else if (token.type == TOK_MINUS || token.type == TOK_EMARK) {
    error_exit(ERR_SYNTAX, (int)token.line, "Line cannot start with an operator");
  } else {
    Node *node = ast_new_expr_stmt(expression());
    node->line = line;
    return node;
  }
}

/**
 * @brief Finishes a statement that starts with an identifier
 *
 * <zvysok-po-id> -> TOK_ASSIGN <vyraz>
 * <zvysok-po-id> -> <zvysok-vyrazu>
 * @param name identifier we already read
 * @param line line of the statement
 * @return statement node
 */
static Node *rest_after_identifier(const char *name, size_t line) {

  if (token.type == TOK_ASSIGN) {
    advance();
    Node *value = expression();
    Node *node = ast_new_assign(name, value);
    node->line = line;
    return node;
  } else {
    token_t first = {.type = TOK_IDENTIFIER,
                     .line = line,
                     .value.string = error_strdup(name)};
    Node *node = ast_new_expr_stmt(expression_rest(&first));
    node->line = line;
    return node;
  }
}

/**
 * @brief Reads an if statement, else is optional (BOOLTHEN)
 *
 * <if>        -> TOK_IF <vyraz> TOK_THEN TOK_EOL <blok> <else-cast>
 * <else-cast> -> TOK_ELSE <za-else>
 * <else-cast> -> eps
 * <za-else>   -> <if>
 * <za-else>   -> TOK_EOL <blok>
 * @return node of the if
 */
static Node *if_construct(void) {
  size_t line = token.line;
  expected_type(TOK_IF, "'if'");
  Node *cond = expression();
  expected_type(TOK_THEN, "'then'");
  expected_type(TOK_EOL, "end of line after 'then'");
  Node *then_block = block();
  Node *else_branch = NULL;

  if (token.type == TOK_ELSE) {
    advance();
    if (token.type == TOK_IF) {
      Node *nested = if_construct();
      else_branch = ast_new_block();
      else_branch->line = nested->line;
      node_list_append(&else_branch->data.block.statements, nested);
    } else {
      expected_type(TOK_EOL, "end of line after 'else'");
      else_branch = block();
    }
  }
  Node *node = ast_new_if(cond, then_block, else_branch);
  node->line = line;
  return node;
}

/**
 * @brief Reads a while loop
 *
 * <while> -> TOK_WHILE <vyraz> TOK_DO TOK_EOL <blok>
 * @return node of the loop
 */
static Node *while_construct(void) {
  size_t line = token.line;
  expected_type(TOK_WHILE, "'while'");
  Node *cond = expression();
  expected_type(TOK_DO, "'do'");
  expected_type(TOK_EOL, "end of line after 'do'");
  Node *body = block();
  Node *node = ast_new_while(cond, body);
  node->line = line;
  return node;
}

/**
 * @brief Reads an expression using expression.c
 * @return expression node
 */
static Node *expression(void) { return parse_expression(scan, &token, NULL); }

/**
 * @brief Reads an expression whose first identifier we already read
 * @param first identifier token, expression.c frees it
 * @return expression node
 */
static Node *expression_rest(token_t *first) {
  return parse_expression(scan, &token, first);
}

/**
 * @brief Reads the whole program and builds the AST
 *
 * <program> -> <prolog> <zoznam-funkcii> TOK_EOF
 * @param scanner scanner to read from
 * @param root    output: root of the tree
 */
void parse_program(scanner_t *scanner, Node **root) {

  scan = scanner;
  token = get_next_token(scan);
  Node *program = ast_new_program();
  program->line = token.line;
  *root = program;
  prolog();
  function_list(program);

  expected_type(TOK_EOF, "end of file");
}

/**
 * @brief Reads a data type
 *
 * <typ> -> TOK_INT | TOK_DOUBLE | TOK_STRING | TOK_UNIT | TOK_BOOLEAN
 * @return the type
 */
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
  } else if (token.type == TOK_BOOLEAN) {
    advance();
    return TYPE_BOOL;
  } else if (token.type == TOK_IDENTIFIER) {
    error_exit(ERR_SEM_UNDEFINED, (int)token.line, "Unknown type '%s'",
               token.value.string);
  } else {
    error_exit(ERR_SYNTAX, (int)token.line, "Expected data type");
  }
}

/**
 * @brief Reads the return type of a function if it is there
 *
 * <navratovy-typ> -> TOK_COLON <typ>
 * <navratovy-typ> -> eps
 * @return the type, or TYPE_UNKNOWN if it is missing
 */
static DataType return_type(void) {
  if (token.type == TOK_COLON) {
    advance();
    return type();
  } else {
    return TYPE_UNKNOWN;
  }
}

/**
 * @brief Reads the type of a variable if it is there
 *
 * <volitelny-typ> -> TOK_COLON <typ>
 * <volitelny-typ> -> eps
 * @return the type, or TYPE_UNKNOWN if it is missing
 */
static DataType optional_type(void) {
  if (token.type == TOK_COLON) {
    advance();
    return type();
  } else {
    return TYPE_UNKNOWN;
  }
}

/**
 * @brief Reads the @main annotation if it is there
 *
 * <anotacia> -> TOK_MAIN_ANNOTATION <volitelny-eol>
 * <anotacia> -> eps
 * @return true if the function has @main
 */
static bool annotation(void) {
  if (token.type == TOK_MAIN_ANNOTATION) {
    advance();
    optional_eol();
    return true;
  } else {
    return false;
  }
}