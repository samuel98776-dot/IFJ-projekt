// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: scanner.c
//
// Authors:
//	Samuel Cagalinec (xcagals00)

#include "scanner.h"
#include "dstring.h"
#include "error.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

/** Position of the scanner inside an interpolated string s"...". */
typedef enum {
  INTERP_NONE,      /**< not inside an interpolated string */
  INTERP_PART_NEXT, /**< next token is a text part */
  INTERP_ID_NEXT,   /**< next token is the identifier after $ */
  INTERP_EXPR,      /**< inside ${ }, normal tokens until } */
  INTERP_END_NEXT,  /**< string is closed, next token is TOK_INTERP_END */
} InterpState;

struct scanner {
  FILE *file;
  size_t line;            /**< current position in the input, from 1 */
  size_t column;
  size_t previous_column; /**< column before the last read, return_char uses
                               it to undo a '\n' */

  size_t *indent_stack;   /**< indentation levels, the bottom one is 0 */
  size_t indent_size;     /**< number of levels on the stack */
  size_t indent_capacity;
  size_t pending_dedents; /**< DEDENT tokens still to be returned */
  bool at_line_start;     /**< next token starts a new line */
  bool pending_dot;       /**< DOT read after a number, returned next */

  InterpState interp_state;
  bool interp_multiline; /**< interpolated string is s"""...""" */

  size_t bracket_depth; /**< open ( and [, a newline inside them does not
                             end the line */
};

/** Keyword and its token type. */
typedef struct {
  const char *word;
  TokenType type;
} keyword_t;

// AI: vygenerovala tabulku klucovych slov (dvojice slovo a typ tokenu).
// „Napíš v C typ keyword_t (dvojica: reťazec kľúčového slova a TokenType) a
// statickú konštantnú tabuľku KEYWORDS so všetkými kľúčovými slovami zo
// špecifikácie IFJ26, (priložený screenshot), vrátane kľúčových slov rozšírení,
// a s literálmi true a false z rozšírenia BOOLTHEN. Každé slovo priraď k
// zodpovedajúcemu tokenu z môjho enumu TokenType."

static const keyword_t KEYWORDS[] = {
    /* basic assignment (specification 1.1) */
    {"def", TOK_DEF},
    {"do", TOK_DO},
    {"Double", TOK_DOUBLE},
    {"else", TOK_ELSE},
    {"if", TOK_IF},
    {"import", TOK_IMPORT},
    {"Int", TOK_INT},
    {"return", TOK_RETURN},
    {"String", TOK_STRING},
    {"then", TOK_THEN},
    {"Unit", TOK_UNIT},
    {"val", TOK_VAL},
    {"var", TOK_VAR},
    {"while", TOK_WHILE},
    /* extensions (specification 1.1) */
    {"Boolean", TOK_BOOLEAN},
    {"case", TOK_CASE},
    {"class", TOK_CLASS},
    {"extension", TOK_EXTENSION},
    {"for", TOK_FOR},
    {"List", TOK_LIST},
    {"match", TOK_MATCH},
    {"type", TOK_TYPE},
    /* boolean literals (BOOLTHEN, 5.2) */
    {"true", TOK_TRUE},
    {"false", TOK_FALSE},
};

/* The indentation stack starts with level 0 and room for 8 levels. */
scanner_t *scanner_create(FILE *input) {
  scanner_t *s = malloc(sizeof(struct scanner));
  if (s == NULL)
    return NULL;
  s->file = input;
  s->line = 1;
  s->column = 1;
  s->previous_column = 1;

  s->indent_stack = malloc(8 * sizeof(size_t));
  if (s->indent_stack == NULL) {
    free(s);
    return NULL;
  }
  s->indent_stack[0] = 0;
  s->indent_size = 1;
  s->indent_capacity = 8;
  s->pending_dedents = 0;
  s->at_line_start = true;
  s->bracket_depth = 0;
  s->pending_dot = false;

  s->interp_state = INTERP_NONE;
  s->interp_multiline = false;
  return s;
}

void scanner_destroy(scanner_t *s) {
  if (s == NULL)
    return;
  free(s->indent_stack);
  free(s);
}

/* Only these types own a string in value. */
void token_free(token_t *t) {
  if (t == NULL)
    return;
  if (t->type == TOK_IDENTIFIER || t->type == TOK_STRING_LIT ||
      t->type == TOK_INTERP_PART) {
    free(t->value.string);
    t->value.string = NULL;
  }
}

/* Reads one character and updates line and column. */
static int read_char(scanner_t *s) {
  int sign = fgetc(s->file);
  if (sign == EOF)
    return EOF;
  s->previous_column = s->column;
  if (sign == '\n') {
    s->line++;
    s->column = 1;
  } else
    s->column++;
  return sign;
}

/* Puts a character back to the input. Only one character can be returned
 * before the next read, ungetc and previous_column keep just one. */
static void return_char(int sign, scanner_t *s) {
  if (sign == EOF)
    return;
  ungetc(sign, s->file);
  if (sign == '\n') {
    s->line--;
    s->column = s->previous_column;
  } else
    s->column--;
}

/* Reads digits starting with c into ds, '_' between two digits is skipped.
 * Returns the first character after the digits, it is not put back. */
static int read_digits(scanner_t *s, dstring_t *ds, int c, size_t line) {
  while (isdigit(c) || c == '_') {
    if (c == '_') {
      c = read_char(s);
      if (!isdigit(c)) {
        dstring_free(ds);
        error_exit(ERR_LEXICAL, line,
                   "podtrzitko musi byt medzi dvoma cislicami");
      }
    }
    if (!dstring_append(ds, c))
      error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nedostatok pamate");
    c = read_char(s);
  }
  return (c);
}

/* Skips a block comment after its opening, nested comments are counted with
 * depth. Returns true if the comment contained a newline. */
static bool skip_block_comment(scanner_t *s, size_t line) {
  size_t depth = 1;
  bool had_newline = false;

  while (depth > 0) {
    int c = read_char(s);
    if (c == EOF) {
      error_exit(ERR_LEXICAL, line, "neukonceny komentar");
    } else if (c == '\n') {
      had_newline = true;
    } else if (c == '/') {
      int n = read_char(s);
      if (n == '*')
        depth++;
      else
        return_char(n, s);
    } else if (c == '*') {
      int n = read_char(s);
      if (n == '/')
        depth--;
      else
        return_char(n, s);
    }
  }
  return had_newline;
}

/* Reads the character after a backslash and appends what it stands for. */
static void read_escape(scanner_t *s, dstring_t *ds, size_t line) {
  int c = read_char(s);
  switch (c) {
  case '\\':
    dstring_append(ds, '\\');
    break;
  case '"':
    dstring_append(ds, '"');
    break;
  case 'r':
    dstring_append(ds, '\r');
    break;
  case 't':
    dstring_append(ds, '\t');
    break;
  case 'n':
    dstring_append(ds, '\n');
    break;
  default:
    dstring_free(ds);
    error_exit(ERR_LEXICAL, line, "neznama escape sekvencia");
  }
}

/* Reads a text part of an interpolated string until $name, ${ or the end of
 * the string, and sets interp_state to the token that comes next. */
static token_t read_interp_part(scanner_t *s) {
  token_t tok = {0};
  dstring_t ds;
  tok.type = TOK_INTERP_PART;
  tok.line = s->line;
  tok.column = s->column;

  if (!dstring_init(&ds))
    error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nedostatok pamate");

  while (1) {
    int c = read_char(s);
    if (c == EOF) {
      dstring_free(&ds);
      error_exit(ERR_LEXICAL, tok.line, "neukonceny retazec");
    } else if (c == '\n' && !s->interp_multiline) {
      dstring_free(&ds);
      error_exit(ERR_LEXICAL, tok.line, "neukonceny retazec");
    } else if (c == '"') {
      // end of the string; inside """ a single " or "" is just text
      if (!s->interp_multiline) {
        s->interp_state = INTERP_END_NEXT;
        tok.value.string = dstring_take(&ds);
        return tok;
      } else {
        int n = read_char(s);
        if (n == '"') {
          int m = read_char(s);
          if (m == '"') {
            s->interp_state = INTERP_END_NEXT;
            tok.value.string = dstring_take(&ds);
            return tok;
          }
          dstring_append(&ds, c);
          dstring_append(&ds, n);
          return_char(m, s);
        } else {
          dstring_append(&ds, c);
          return_char(n, s);
        }
      }
    } else if (c == '$') {
      int n = read_char(s);
      // $$ is a literal $, ${ starts an expression, $name an identifier
      if (n == '$')
        dstring_append(&ds, n);
      else if (n == '{') {
        s->interp_state = INTERP_EXPR;
        tok.value.string = dstring_take(&ds);
        return tok;

      } else if (isalpha(n) || n == '_') {
        // the identifier is read by the next call
        return_char(n, s);
        s->interp_state = INTERP_ID_NEXT;
        tok.value.string = dstring_take(&ds);
        return tok;
      } else {
        dstring_free(&ds);
        error_exit(ERR_LEXICAL, tok.line,
                   "za $ musi nasledovat identifikator, { alebo $");
      }
      // escape sequences only in single-line strings, """ is raw text
    } else if (c == '\\' && !s->interp_multiline) {
      read_escape(s, &ds, tok.line);
    } else {
      dstring_append(&ds, c);
    }
  }
}

/* Reads letters, digits and '_' starting with c into ds. */
static void read_word(dstring_t *ds, int c, scanner_t *s) {
  while (c == '_' || isalnum(c)) {
    if (!dstring_append(ds, c))
      error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nedostatok pamate");
    c = read_char(s);
  }
  return_char(c, s);
}

/* After a multiline block comment only spaces, another comment or the end of
 * the line may follow on its last line. */
static void skip_after_block_comment(scanner_t *s, bool multiline) {
  int c = read_char(s);
  while (c == ' ' || c == '\t')
    c = read_char(s);
  if (multiline && c != '\n' && c != EOF && c != '/')
    error_exit(ERR_SYNTAX, s->line,
               "za viacriadkovym komentarom nesmu byt dalsie tokeny");
  return_char(c, s);
}

/* Order: tokens of an interpolated string, pending DEDENT and DOT tokens,
 * indentation at the start of a line, then one token from the input. */
token_t get_next_token(scanner_t *s) {
  token_t tok = {0};
  dstring_t ds;
  int c;
  size_t space_counter = 0;
  size_t top = 0;
  bool saw_tab = false;
  bool is_double = false;

  // inside an interpolated string the state decides the next token
  switch (s->interp_state) {
  case INTERP_PART_NEXT:
    return read_interp_part(s);

  case INTERP_ID_NEXT: {
    tok.line = s->line;
    tok.column = s->column;
    if (!dstring_init(&ds))
      error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nedostatok pamate");
    c = read_char(s);

    read_word(&ds, c, s);

    s->interp_state = INTERP_PART_NEXT;
    tok.type = TOK_IDENTIFIER;
    tok.value.string = dstring_take(&ds);
    return tok;
  }

  case INTERP_END_NEXT: {
    s->interp_state = INTERP_NONE;
    tok.line = s->line;
    tok.column = s->column;
    tok.type = TOK_INTERP_END;
    return tok;
  }
  default:
    break;
  }

  // when more levels end at once, one DEDENT is returned per call
  if (s->pending_dedents > 0) {
    s->pending_dedents--;
    tok.type = TOK_DEDENT;
    tok.line = s->line;
    return tok;
  }

  // '.' after a whole number was already read (see the number part)
  if (s->pending_dot) {
    s->pending_dot = false;
    tok.type = TOK_DOT;
    tok.line = s->line;
    return tok;
  }

  // Start of a line: skip empty lines and comment lines, count the spaces of
  // the first real line and compare them with the indentation stack.
  if (s->at_line_start) {
    c = read_char(s);
    while (c == ' ' || c == '\t' || c == '\n' || c == '/') {
      if (c == ' ')
        space_counter++;
      else if (c == '\n') {
        space_counter = 0;
        saw_tab = false;
      } else if (c == '/') {
        int n = read_char(s);
        if (n == '/') {
          while (c != '\n' && c != EOF)
            c = read_char(s);
          if (c == '\n') {
            space_counter = 0;
            saw_tab = false;
          }
        } else if (n == '*') {
          bool multiline = skip_block_comment(s, s->line);
          skip_after_block_comment(s, multiline);
          if (multiline) {
            space_counter = 0;
            saw_tab = false;
          }
        } else
          error_exit(ERR_SYNTAX, s->line, "riadok nesmie zacinat operatorom");
      } else
        saw_tab = true;
      c = read_char(s);
    }
    return_char(c, s);

    if (saw_tab == true && c != EOF)
      error_exit(ERR_LEXICAL, s->line, "tabulator v odsadeni");

    if (c != EOF) {
      s->at_line_start = false;
      // same indentation returns no token, the line continues below
      top = s->indent_stack[s->indent_size - 1];
      // deeper indentation: push the new level and return INDENT
      if (space_counter > top) {
        if (s->indent_size == s->indent_capacity) {
          size_t *helper_stack = realloc(
              s->indent_stack, (s->indent_capacity * 2) * sizeof(size_t));
          if (helper_stack == NULL)
            error_exit(ERR_INTERNAL, LINE_UNKNOWN, "chyba prekladaca");

          s->indent_stack = helper_stack;
          s->indent_capacity = s->indent_capacity * 2;
        }
        s->indent_stack[s->indent_size] = space_counter;
        s->indent_size++;
        tok.type = TOK_INDENT;
        tok.line = s->line;
        return tok;
      }

      else if (space_counter < top) {
        // pop the deeper levels, the line has to match one of the remaining
        // levels exactly; first DEDENT now, the rest in the next calls
        while (s->indent_stack[s->indent_size - 1] > space_counter) {
          s->indent_size--;
          s->pending_dedents++;
        }
        if (s->indent_stack[s->indent_size - 1] != space_counter) {
          error_exit(ERR_SYNTAX, s->line, "nespravna uroven odsadenia");
        }
        s->pending_dedents--;
        tok.type = TOK_DEDENT;
        tok.line = s->line;
        return tok;
      }
    }

    else {
      // end of input closes all open indentation levels
      if (s->indent_size > 1) {
        s->pending_dedents = s->indent_size - 1;
        s->indent_size = 1;
        s->pending_dedents--;
        tok.type = TOK_DEDENT;
        tok.line = s->line;
        return tok;
      }
    }
  }
  // skip spaces, the token starts at the first other character
  do {
    tok.line = s->line;
    tok.column = s->column;
    c = read_char(s);
  } while (c == ' ' || c == '\t');

  /* identifier, _ or keyword */
  if (isalpha(c) || c == '_') {
    // s" starts an interpolated string, s""" a multiline one, s"" is an
    // empty string literal
    if (c == 's') {
      int n = read_char(s);
      if (n == '"') {
        if (s->interp_state != INTERP_NONE)
          error_exit(ERR_LEXICAL, tok.line,
                     "vnorena interpolacia nie je podporovana");

        int m = read_char(s);
        if (m != '"') {
          return_char(m, s);
          s->interp_multiline = false;
        } else {
          int o = read_char(s);
          if (o == '"')
            s->interp_multiline = true;
          else {
            return_char(o, s);
            if (!dstring_init(&ds))
              error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nedostatok pamate");

            tok.type = TOK_STRING_LIT;
            tok.value.string = dstring_take(&ds);
            return tok;
          }
        }
        s->interp_state = INTERP_PART_NEXT;
        tok.type = TOK_INTERP_START;
        return tok;
      } else
        return_char(n, s);
    }
    if (!dstring_init(&ds))
      error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nedostatok pamate");

    read_word(&ds, c, s);

    if (ds.length == 1 && ds.data[0] == '_') {
      dstring_free(&ds);
      tok.type = TOK_UNDERSCORE;
      return tok;
    }

    for (size_t i = 0; i < sizeof(KEYWORDS) / sizeof(KEYWORDS[0]); i++) {
      if (strcmp(ds.data, KEYWORDS[i].word) == 0) {
        dstring_free(&ds);
        tok.type = KEYWORDS[i].type;
        return tok;
      }
    }

    tok.type = TOK_IDENTIFIER;
    tok.value.string = dstring_take(&ds);
    return tok;
  }

  // a number may also start with a dot, e.g. .5
  bool leading_dot = false;
  if (c == '.') {
    int n = read_char(s);
    return_char(n, s);
    if (isdigit(n))
      leading_dot = true;
  }

  if (isdigit(c) || leading_dot) {
    is_double = false;
    if (!dstring_init(&ds))
      error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nedostatok pamate");

    // 0 can not be followed by another digit
    if (c == '0') {
      int n = read_char(s);

      if (isdigit(n) || n == '_') {
        dstring_free(&ds);
        error_exit(ERR_LEXICAL, tok.line,
                   "nenulove cislo nemoze zacinat nulou");
      }
      return_char(n, s);
    }

    c = read_digits(s, &ds, c, tok.line);

    // with a leading dot read_digits reads nothing and returns the '.'
    if (c == '.') {
      int n = read_char(s);
      if (isdigit(n)) {
        is_double = true;
        dstring_append(&ds, c);
        c = n;
        c = read_digits(s, &ds, c, tok.line);
      } else {
        // '.' is not followed by a digit, so it is a separate DOT token;
        // n was already put back, so DOT is returned by the next call
        return_char(n, s);
        s->pending_dot = true;
        tok.type = TOK_WHOLE_NUM;
        tok.value.whole_num = (int32_t)strtol(ds.data, NULL, 10);
        dstring_free(&ds);
        return tok;
      }
    }

    // exponent with an optional sign
    if (c == 'e' || c == 'E') {
      is_double = true;
      dstring_append(&ds, c);
      c = read_char(s);
      if (c == '+' || c == '-') {
        dstring_append(&ds, c);
        c = read_char(s);
      }
      if (!isdigit(c)) {
        dstring_free(&ds);
        error_exit(ERR_LEXICAL, tok.line, "exponent bez cislic");
      } else
        c = read_digits(s, &ds, c, tok.line);
    }

    // suffix d makes the number a Double, it is not part of the value
    if (c == 'd' || c == 'D') {
      is_double = true;
      c = read_char(s);
    }

    return_char(c, s);

    if (is_double) {
      tok.type = TOK_DECIMAL_NUM;
      tok.value.decimal_num = strtod(ds.data, NULL);
      dstring_free(&ds);
      return tok;
    }

    tok.type = TOK_WHOLE_NUM;
    tok.value.whole_num = (int32_t)strtol(ds.data, NULL, 10);
    dstring_free(&ds);
    return tok;
  }

  // AI: vygenerovala len kostru switchu (zoznam case pre jednotlive znaky),
  // obsah a logiku vetiev som pisal sam.
  // Prompt: Vygeneruj kostru switch podla danych cases (screenshot word
  // dokumentu)
  switch (c) {
  case EOF: {
    if (s->interp_state == INTERP_EXPR)
      error_exit(ERR_LEXICAL, tok.line, "neukonceny retazec");

    // the last line has no '\n', end it with EOL first
    if (!s->at_line_start) {
      s->at_line_start = true;
      tok.type = TOK_EOL;
      return tok;
    }
    tok.type = TOK_EOF;
    return tok;
  }

  case '\n': {
    if (s->interp_state == INTERP_EXPR)
      error_exit(ERR_LEXICAL, tok.line, "neukonceny retazec");

    // Inside ( or [ the newline does not end the line. Skip empty and comment
    // lines, the next line has to be indented more than the current level.
    if (s->bracket_depth > 0) {
      c = read_char(s);
      while (c == ' ' || c == '\t' || c == '\n' || c == '/') {
        if (c == ' ')
          space_counter++;
        else if (c == '\n') {
          space_counter = 0;
          saw_tab = false;
        } else if (c == '/') {
          int n = read_char(s);
          if (n == '*') {
            bool multiline = skip_block_comment(s, s->line);
            skip_after_block_comment(s, multiline);
            if (multiline) {
              space_counter = 0;
              saw_tab = false;
            }
          }

          else if (n != '/') {
            return_char(n, s);
            break;
          }

          else {
            while (c != '\n' && c != EOF)
              c = read_char(s);
            if (c == '\n') {
              space_counter = 0;
              saw_tab = false;
            }
          }
        } else
          saw_tab = true;
        c = read_char(s);
      }
      if (c != '/')
        return_char(c, s);

      if (saw_tab == true && c != EOF)
        error_exit(ERR_LEXICAL, s->line, "tabulator v odsadeni");

      if (space_counter <= s->indent_stack[s->indent_size - 1])
        error_exit(ERR_SYNTAX, s->line,
                   "pokracovaci riadok musi byt odsadeny viac");

      // the loop stopped on a '/' that is not a comment, so it is division
      if (c == '/') {
        tok.type = TOK_DIVIDE;
        return tok;
      }
      // continue with the first token of the next line
      return get_next_token(s);
    }
    tok.type = TOK_EOL;
    s->at_line_start = true;
    return tok;
  }

  // brackets are counted because of the line continuation
  case '(':
    tok.type = TOK_L_PTHESIS;
    s->bracket_depth++;
    return tok;
  case ')':
    tok.type = TOK_R_PTHESIS;
    if (s->bracket_depth > 0)
      s->bracket_depth--;
    return tok;
  case '[':
    tok.type = TOK_LBRACKET;
    s->bracket_depth++;
    return tok;
  case ']':
    tok.type = TOK_RBRACKET;
    if (s->bracket_depth > 0)
      s->bracket_depth--;
    return tok;
  case ',':
    tok.type = TOK_COMMA;
    return tok;
  case ';':
    tok.type = TOK_SEMICOLON;
    return tok;
  case ':':
    tok.type = TOK_COLON;
    return tok;
  case '*':
    tok.type = TOK_MULTIPLY;
    return tok;
  case '.':
    tok.type = TOK_DOT;
    return tok;

  case '/': {
    int n = read_char(s);
    if (n == '/') {
      while (c != '\n' && c != EOF) {
        c = read_char(s);
      }
      // the '\n' is put back, so the line still ends with EOL
      return_char(c, s);
      return get_next_token(s);
    }

    else if (n == '*') {
      bool multiline = skip_block_comment(s, tok.line);
      skip_after_block_comment(s, multiline);
      return get_next_token(s);
    }

    else {
      return_char(n, s);
      tok.type = TOK_DIVIDE;
      return tok;
    }
  }

  case '"': {
    if (!dstring_init(&ds))
      error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nedostatok pamate");

    c = read_char(s);
    if (c == '"') {
      int n = read_char(s);
      if (n == '"') {
        // """ multiline string: raw text until """, no escape sequences
        while (1) {
          c = read_char(s);
          if (c == EOF) {
            dstring_free(&ds);
            error_exit(ERR_LEXICAL, tok.line, "neukonceny retazec");
          } else if (c == '"') {
            n = read_char(s);
            if (n == '"') {
              int m = read_char(s);
              if (m == '"')
                break;
              dstring_append(&ds, c);
              dstring_append(&ds, n);
              return_char(m, s);
            } else {
              dstring_append(&ds, c);
              return_char(n, s);
            }
          } else
            dstring_append(&ds, c);
        }
        tok.type = TOK_STRING_LIT;
        tok.value.string = dstring_take(&ds);
        return tok;
      } else {
        // "" is an empty string
        return_char(n, s);
        tok.type = TOK_STRING_LIT;
        tok.value.string = dstring_take(&ds);
        return tok;
      }
    } else
      return_char(c, s);

    // single-line string with escape sequences
    while (1) {
      c = read_char(s);
      if (c == '"')
        break;
      if (c == '\n' || c == EOF) {
        dstring_free(&ds);
        error_exit(ERR_LEXICAL, tok.line, "neukonceny retazec");
      }
      if (c == '\\') {
        read_escape(s, &ds, tok.line);
      } else
        dstring_append(&ds, c);
    }
    tok.type = TOK_STRING_LIT;
    tok.value.string = dstring_take(&ds);
    return tok;
  }

  case '<': {
    int n = read_char(s);
    if (n == '=')
      tok.type = TOK_LESSQ;
    else if (n == '-')
      tok.type = TOK_LARROW;
    else {
      return_char(n, s);
      tok.type = TOK_LESS;
    }
    return tok;
  }

  case '>': {
    int n = read_char(s);
    if (n == '=')
      tok.type = TOK_MOREQ;
    else {
      return_char(n, s);
      tok.type = TOK_MORE;
    }
    return tok;
  }

  case '=': {
    int n = read_char(s);
    if (n == '=')
      tok.type = TOK_EQUAL;
    else if (n == '>')
      tok.type = TOK_RARROW;
    else {
      return_char(n, s);
      tok.type = TOK_ASSIGN;
    }
    return tok;
  }

  case '!': {
    int n = read_char(s);
    if (n == '=')
      tok.type = TOK_UNEQUAL;
    else {
      return_char(n, s);
      tok.type = TOK_EMARK;
    }
    return tok;
  }

  case '+': {
    int n = read_char(s);
    if (n == '+')
      tok.type = TOK_CONCAT;
    else {
      return_char(n, s);
      tok.type = TOK_PLUS;
    }
    return tok;
  }

  case '|': {
    int n = read_char(s);
    if (n == '|')
      tok.type = TOK_OR;
    else {
      return_char(n, s);
      tok.type = TOK_PIPE;
    }
    return tok;
  }

  case '&': {
    int n = read_char(s);
    if (n == '&') {
      tok.type = TOK_AND;
      return tok;
    }
    error_exit(ERR_LEXICAL, tok.line, "samotny znak '&' nie je operator");
  }

  case '-': {
    tok.type = TOK_MINUS;
    return tok;
  }

  case '@': {
    if (!dstring_init(&ds))
      error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nedostatok pamate");

    c = read_char(s);
    read_word(&ds, c, s);

    if (strcmp(ds.data, "main") != 0)
      error_exit(ERR_LEXICAL, tok.line, "za '@' musi nasledovat main");

    dstring_free(&ds);
    tok.type = TOK_MAIN_ANNOTATION;
    return tok;
  }

  case '}': {
    // } ends the ${ } expression, the text of the string continues
    if (s->interp_state == INTERP_EXPR) {
      s->interp_state = INTERP_PART_NEXT;
      return get_next_token(s);
    }
    break;
  }
  default:
    break;
  }
  error_exit(ERR_LEXICAL, tok.line, "neznamy znak '%c'", c);
}