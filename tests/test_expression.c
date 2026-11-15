// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: test_expression.c
//
// Authors:
//   Matej Nunhardt (xnunham00)

// AI-generated code:
// Prompt: "Write a test program in C for my expression parser. Build an array
// of tokens for each test expression and feed it to parse_expression through
// a scanner stub (get_next_token returns the tokens from a global array).
// Print the resulting AST in prefix form, e.g. (+ a (* 2 b)), next to the
// expected result, and free the tree after each test. Test operator priority,
// parentheses, left associativity, unary minus, &&, || and !, the end of the
// expression at a token like 'then', function calls with arguments, empty
// and nested calls, and the Unit literal ()."
// (+ attached expression.h, ast.h and scanner.h)

#include "ast.h"
#include "expression.h"
#include <stdio.h>

// provided by scanner_stub.c
extern token_t *stub_tokens;
extern size_t stub_pos;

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
 * @brief Creates an integer literal token
 * @param value Value of the literal
 * @return Integer literal token
 */
static token_t tok_int(int value) {
  token_t t = tok(TOK_WHOLE_NUM);
  t.value.whole_num = value;
  return t;
}

/**
 * @brief Returns the text form of an operator
 * @param op Operator
 * @return Operator as a string, e.g. "+" or "neg"
 */
static const char *op_name(Operator op) {
  switch (op) {
  case OP_PLUS: return "+";
  case OP_MINUS: return "-";
  case OP_MUL: return "*";
  case OP_DIV: return "/";
  case OP_LESS: return "<";
  case OP_LESS_EQ: return "<=";
  case OP_GREATER: return ">";
  case OP_GREATER_EQ: return ">=";
  case OP_EQUAL: return "==";
  case OP_NOT_EQUAL: return "!=";
  case OP_AND: return "&&";
  case OP_OR: return "||";
  case OP_NOT: return "!";
  case OP_NEG: return "neg";
  case OP_INT2FLOAT: return "int2float";
  }
  return "?";
}

/**
 * @brief Prints the expression tree in prefix form, e.g. (+ a (* 2 b))
 * @param node Root of the tree, NULL is printed as "NULL"
 */
static void print_node(const Node *node) {
  if (node == NULL) {
    printf("NULL");
    return;
  }
  switch (node->kind) {
  case NODE_VAR:
    printf("%s", node->data.var.name);
    break;
  case NODE_LITERAL:
    if (node->data.literal.lit.type == TYPE_INT) {
      printf("%lld", node->data.literal.lit.value.int_val);
    } else if (node->data.literal.lit.type == TYPE_UNIT) {
      printf("()");
    } else {
      printf("lit");
    }
    break;
  case NODE_BINOP:
    printf("(%s ", op_name(node->data.binop.op));
    print_node(node->data.binop.left);
    printf(" ");
    print_node(node->data.binop.right);
    printf(")");
    break;
  case NODE_UNOP:
    printf("(%s ", op_name(node->data.unop.op));
    print_node(node->data.unop.operand);
    printf(")");
    break;
  case NODE_CALL:
    printf("%s(", node->data.call.name);
    for (size_t i = 0; i < node->data.call.args.count; i++) {
      if (i > 0) {
        printf(", ");
      }
      print_node(node->data.call.args.items[i]);
    }
    printf(")");
    break;
  default:
    printf("<other node>");
    break;
  }
}

/**
 * @brief Parses the tokens and prints the result next to the expected one
 * @param source Source text of the expression, only printed
 * @param expected Expected tree in prefix form
 * @param tokens Tokens of the expression, the last one must end it (e.g. EOL)
 */
static void run_test(const char *source, const char *expected,
                     token_t *tokens) {
  stub_tokens = tokens;
  stub_pos = 1; // the first token is passed directly as current
  token_t current = tokens[0];

  Node *tree = parse_expression(NULL, &current, NULL);

  printf("%-22s expected: %-22s got: ", source, expected);
  print_node(tree);
  printf("\n");

  ast_free(tree);
}

int main(void) {
  // priority: * before +
  token_t t1[] = {tok_id("a"), tok(TOK_PLUS), tok_int(2), tok(TOK_MULTIPLY),
                  tok_id("b"), tok(TOK_EOL)};
  run_test("a + 2 * b", "(+ a (* 2 b))", t1);

  // parentheses change the priority
  token_t t2[] = {tok(TOK_L_PTHESIS), tok_id("a"), tok(TOK_PLUS), tok_int(2),
                  tok(TOK_R_PTHESIS), tok(TOK_MULTIPLY), tok_id("b"),
                  tok(TOK_EOL)};
  run_test("(a + 2) * b", "(* (+ a 2) b)", t2);

  // left associativity
  token_t t3[] = {tok_id("a"), tok(TOK_MINUS), tok_id("b"), tok(TOK_MINUS),
                  tok_id("c"), tok(TOK_EOL)};
  run_test("a - b - c", "(- (- a b) c)", t3);

  // unary minus
  token_t t4[] = {tok(TOK_MINUS), tok_id("a"), tok(TOK_MULTIPLY), tok_id("b"),
                  tok(TOK_EOL)};
  run_test("-a * b", "(* (neg a) b)", t4);

  // BOOLTHEN: relational, && and !
  token_t t5[] = {tok_id("a"), tok(TOK_LESS), tok_id("b"), tok(TOK_AND),
                  tok(TOK_EMARK), tok_id("c"), tok(TOK_EOL)};
  run_test("a < b && !c", "(&& (< a b) (! c))", t5);

  // the expression ends at a token that cannot continue it
  token_t t6[] = {tok_id("a"), tok(TOK_PLUS), tok_int(1), tok(TOK_THEN)};
  run_test("a + 1 then", "(+ a 1)", t6);

  // FUNEXP: call with arguments inside an expression
  token_t t7[] = {tok_id("foo"), tok(TOK_L_PTHESIS), tok_id("a"),
                  tok(TOK_COMMA), tok_id("b"), tok(TOK_PLUS), tok_int(1),
                  tok(TOK_R_PTHESIS), tok(TOK_MULTIPLY), tok_int(2),
                  tok(TOK_EOL)};
  run_test("foo(a, b + 1) * 2", "(* foo(a, (+ b 1)) 2)", t7);

  // call without arguments
  token_t t8[] = {tok_id("foo"), tok(TOK_L_PTHESIS), tok(TOK_R_PTHESIS),
                  tok(TOK_EOL)};
  run_test("foo()", "foo()", t8);

  // nested calls
  token_t t9[] = {tok_id("f"), tok(TOK_L_PTHESIS), tok_id("g"),
                  tok(TOK_L_PTHESIS), tok_id("x"), tok(TOK_R_PTHESIS),
                  tok(TOK_R_PTHESIS), tok(TOK_EOL)};
  run_test("f(g(x))", "f(g(x))", t9);

  // Unit literal
  token_t t10[] = {tok(TOK_L_PTHESIS), tok(TOK_R_PTHESIS), tok(TOK_EOL)};
  run_test("()", "()", t10);

  // parentheses around a single operand
  token_t t11[] = {tok(TOK_L_PTHESIS), tok_id("a"), tok(TOK_R_PTHESIS),
                   tok(TOK_EOL)};
  run_test("(a)", "a", t11);

  // Unit as an argument of a call
  token_t t12[] = {tok_id("foo"), tok(TOK_L_PTHESIS), tok(TOK_L_PTHESIS),
                   tok(TOK_R_PTHESIS), tok(TOK_R_PTHESIS), tok(TOK_EOL)};
  run_test("foo(())", "foo(())", t12);

  // Unit as an operand of a binary operation
  token_t t13[] = {tok(TOK_L_PTHESIS), tok(TOK_R_PTHESIS), tok(TOK_EQUAL),
                   tok_id("x"), tok(TOK_EOL)};
  run_test("() == x", "(== () x)", t13);

  return 0;
}