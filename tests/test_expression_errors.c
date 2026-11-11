// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: test_expression_errors.c
//
// Authors:
//   Matej Nunhardt (xnunham00)

// AI-generated code:
// Prompt: "Write tests in C that check that syntactically wrong expressions
// end with exit code 2. error_exit terminates the whole program, so run each
// case in a child process (fork) and check its exit code in the parent.
// Feed the tokens to parse_expression through a scanner stub. Test a missing
// operand, unclosed and extra parentheses, two operands without an operator,
// a lone unary operator, an empty expression, chained relational and equality
// operators, and wrong function call arguments."
// (+ attached expression.h, ast.h and scanner.h)

// needed for fork and waitpid with -std=c11
#define _POSIX_C_SOURCE 200809L

#include "ast.h"
#include "expression.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

#define EXPECTED_CODE 2 // syntax error

// provided by scanner_stub.c
extern token_t *stub_tokens;
extern size_t stub_pos;

static int passed = 0; // number of passed tests
static int failed = 0; // number of failed tests

/**
 * @brief Creates a token of the given type without a value
 * @param type Type of the token
 * @return Token on line 1
 */
static token_t tok(TokenType type) {
  token_t t = {0};
  t.type = type;
  t.line = 1;
  return t;
}

/**
 * @brief Creates an identifier token
 * @param name Name of the identifier (not copied, must stay valid)
 * @return Identifier token
 */
static token_t tok_id(char *name) {
  token_t t = tok(TOK_IDENTIFIER);
  t.value.string = name;
  return t;
}

/**
 * @brief Parses the tokens in a child process and checks its exit code
 *
 * The child ends with the code of error_exit, or with 0 if no error was
 * reported. The parent counts the test as passed if the code is
 * EXPECTED_CODE.
 *
 * @param source Source text of the expression, only printed
 * @param tokens Tokens of the expression, the last one must end it
 */
static void run_error_test(const char *source, token_t *tokens) {
  fflush(stdout); // otherwise the child would print the buffer again

  pid_t pid = fork();
  if (pid < 0) {
    perror("fork");
    exit(1);
  }

  if (pid == 0) {
    // child: hide the error message, parse, and end
    if (freopen("/dev/null", "w", stderr) == NULL) {
      _exit(1);
    }
    stub_tokens = tokens;
    stub_pos = 1; // the first token is passed directly as current
    token_t current = tokens[0];
    Node *tree = parse_expression(NULL, &current, NULL);
    ast_free(tree);
    exit(0); // no error was reported
  }

  // parent: wait for the child and check how it ended
  int status;
  waitpid(pid, &status, 0);

  if (WIFEXITED(status) && WEXITSTATUS(status) == EXPECTED_CODE) {
    passed++;
    printf("  OK    %-14s -> exit %d\n", source, EXPECTED_CODE);
  } else if (WIFEXITED(status)) {
    failed++;
    printf("  FAIL  %-14s -> exit %d (expected %d)\n", source,
           WEXITSTATUS(status), EXPECTED_CODE);
  } else {
    // the child did not end normally, e.g. segmentation fault
    failed++;
    printf("  FAIL  %-14s -> crashed (signal %d)\n", source,
           WIFSIGNALED(status) ? WTERMSIG(status) : -1);
  }
}

int main(void) {
  printf("Syntax errors in expressions (expected exit %d):\n", EXPECTED_CODE);

  // missing right operand
  token_t e1[] = {tok_id("a"), tok(TOK_PLUS), tok(TOK_EOL)};
  run_error_test("a +", e1);

  // unclosed parenthesis
  token_t e2[] = {tok(TOK_L_PTHESIS), tok_id("a"), tok(TOK_EOL)};
  run_error_test("(a", e2);

  // extra right parenthesis
  token_t e3[] = {tok_id("a"), tok(TOK_R_PTHESIS), tok(TOK_EOL)};
  run_error_test("a )", e3);

  // two operands without an operator
  token_t e4[] = {tok_id("a"), tok_id("b"), tok(TOK_EOL)};
  run_error_test("a b", e4);

  // missing left operand
  token_t e5[] = {tok(TOK_EQUAL), tok_id("x"), tok(TOK_EOL)};
  run_error_test("== x", e5);

  // unary operator without an operand
  token_t e6[] = {tok(TOK_EMARK), tok(TOK_EOL)};
  run_error_test("!", e6);

  // empty expression
  token_t e7[] = {tok(TOK_EOL)};
  run_error_test("(empty)", e7);

  // relational operators are not associative
  token_t e8[] = {tok_id("a"), tok(TOK_LESS), tok_id("b"), tok(TOK_LESS),
                  tok_id("c"), tok(TOK_EOL)};
  run_error_test("a < b < c", e8);

  // equality operators are not associative
  token_t e9[] = {tok_id("a"), tok(TOK_EQUAL), tok_id("b"), tok(TOK_EQUAL),
                  tok_id("c"), tok(TOK_EOL)};
  run_error_test("a == b == c", e9);

  // missing argument after ','
  token_t e10[] = {tok_id("foo"), tok(TOK_L_PTHESIS), tok_id("a"),
                   tok(TOK_COMMA), tok(TOK_EOL)};
  run_error_test("foo(a,", e10);

  // missing ',' between arguments
  token_t e11[] = {tok_id("foo"), tok(TOK_L_PTHESIS), tok_id("a"), tok_id("b"),
                   tok(TOK_R_PTHESIS), tok(TOK_EOL)};
  run_error_test("foo(a b)", e11);

  printf("\n%d passed, %d failed\n", passed, failed);
  return failed == 0 ? 0 : 1;
}