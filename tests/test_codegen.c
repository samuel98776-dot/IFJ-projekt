#include "ast.h"
#include "codegen.h"
#include "error.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ---------- helpers for building the AST by hand ---------- */
static Node *lit_int(long long v) {
  Literal l = {.type = TYPE_INT, .value.int_val = v};
  return ast_new_literal(l);
}
static Node *lit_str(const char *s) {
  Literal l = {.type = TYPE_STRING, .value.string_val = (char *)s};
  return ast_new_literal(l);
}
static Node *lit_bool(bool b) {
  Literal l = {.type = TYPE_BOOL, .value.bool_val = b};
  return ast_new_literal(l);
}
static Node *call1(const char *name, Node *a) {
  Node *c = ast_new_call(name);
  node_list_append(&c->data.call.args, a);
  return c;
}
static Node *call2(const char *name, Node *a, Node *b) {
  Node *c = call1(name, a);
  node_list_append(&c->data.call.args, b);
  return c;
}
static Node *call3(const char *name, Node *a, Node *b, Node *c3) {
  Node *c = call2(name, a, b);
  node_list_append(&c->data.call.args, c3);
  return c;
}
static Node *block1(Node *s1) {
  Node *b = ast_new_block();
  node_list_append(&b->data.block.statements, s1);
  return b;
}
static Node *block2(Node *s1, Node *s2) {
  Node *b = block1(s1);
  node_list_append(&b->data.block.statements, s2);
  return b;
}
static Node *block3(Node *s1, Node *s2, Node *s3) {
  Node *b = block2(s1, s2);
  node_list_append(&b->data.block.statements, s3);
  return b;
}
static Node *print_stmt(Node *arg) {
  return ast_new_expr_stmt(call1("print", arg));
}
/* program with only @main run(): Unit = body */
static Node *main_only(Node *body) {
  Node *prog = ast_new_program();
  node_list_append(&prog->data.program.functions,
                   ast_new_func_def("run", NULL, 0, TYPE_UNIT, true, body));
  return prog;
}
/* program with one helper function + @main */
static Node *with_helper(Node *helper, Node *main_body) {
  Node *prog = ast_new_program();
  node_list_append(&prog->data.program.functions, helper);
  node_list_append(&prog->data.program.functions,
                   ast_new_func_def("run", NULL, 0, TYPE_UNIT, true, main_body));
  return prog;
}
static Param *params1(const char *name) {
  Param *p = error_malloc(sizeof *p);
  p->name = error_strdup(name);
  p->type = TYPE_INT;
  return p;
}

/* ---------- tests ---------- */

/* 1: print(2 + 3)                       -> "5"  */
static Node *t1(void) {
  return main_only(block1(print_stmt(
      ast_new_binop(OP_PLUS, lit_int(2), lit_int(3)))));
}

/* 2: def add(a,b)=a+b ; print(add(2,3)) -> "5"  */
static Node *t2(void) {
  Param *ps = error_malloc(2 * sizeof *ps);
  ps[0].name = error_strdup("a"); ps[0].type = TYPE_INT;
  ps[1].name = error_strdup("b"); ps[1].type = TYPE_INT;
  Node *sum = ast_new_binop(OP_PLUS, ast_new_var("a"), ast_new_var("b"));
  Node *add = ast_new_func_def("add", ps, 2, TYPE_INT,
                               false, block1(ast_new_expr_stmt(sum)));
  return with_helper(add, block1(print_stmt(
      call2("add", lit_int(2), lit_int(3)))));
}

/* 3: ord("A", 0)                        -> "65" */
static Node *t3(void) {
  return main_only(block1(print_stmt(call2("ord", lit_str("A"), lit_int(0)))));
}

/* 4: ord("A", 1)  (index out of range)  -> "-1" */
static Node *t4(void) {
  return main_only(block1(print_stmt(call2("ord", lit_str("A"), lit_int(1)))));
}

/* 5: ord("", 0)   (empty string)        -> "-1" */
static Node *t5(void) {
  return main_only(block1(print_stmt(call2("ord", lit_str(""), lit_int(0)))));
}

/* 6: subStr("abcd", 1, 3)               -> "bc" */
static Node *t6(void) {
  return main_only(block1(print_stmt(
      call3("subStr", lit_str("abcd"), lit_int(1), lit_int(3)))));
}

/* 7: subStr("abc", 0, 5)  (end > length) -> no output, exit code 40 */
static Node *t7(void) {
  return main_only(block1(print_stmt(
      call3("subStr", lit_str("abc"), lit_int(0), lit_int(5)))));
}

/* helper g(): prints "X", returns 1 */
static Node *make_g(void) {
  Node *body = block2(print_stmt(lit_str("X")),
                      ast_new_expr_stmt(lit_int(1)));
  return ast_new_func_def("g", NULL, 0, TYPE_INT, false, body);
}
static Node *if_print(Node *cond) {
  return ast_new_if(cond, block1(print_stmt(lit_str("A"))),
                    block1(print_stmt(lit_str("B"))));
}

/* 8: if false && (g() == 1) then "A" else "B"
      short-circuit: g() must NOT run    -> "B"  (no X) */
static Node *t8(void) {
  Node *right = ast_new_binop(OP_EQUAL, ast_new_call("g"), lit_int(1));
  Node *cond = ast_new_binop(OP_AND, lit_bool(false), right);
  return with_helper(make_g(), block1(if_print(cond)));
}

/* 9: if true || (g() == 1) then "A" else "B"
      short-circuit: g() must NOT run    -> "A"  (no X) */
static Node *t9(void) {
  Node *right = ast_new_binop(OP_EQUAL, ast_new_call("g"), lit_int(1));
  Node *cond = ast_new_binop(OP_OR, lit_bool(true), right);
  return with_helper(make_g(), block1(if_print(cond)));
}

/* 10: var i = 0; while i < 3 do { print(i); i = i + 1 }  -> "012" */
static Node *t10(void) {
  Node *def = ast_new_var_def("i", true, TYPE_UNKNOWN, lit_int(0));
  Node *cond = ast_new_binop(OP_LESS, ast_new_var("i"), lit_int(3));
  Node *inc = ast_new_assign(
      "i", ast_new_binop(OP_PLUS, ast_new_var("i"), lit_int(1)));
  Node *loop = ast_new_while(cond, block2(print_stmt(ast_new_var("i")), inc));
  return main_only(block2(def, loop));
}

/* 11: if 1 < 2 then print("yes") else print("no")  -> "yes" */
static Node *t11(void) {
  Node *cond = ast_new_binop(OP_LESS, lit_int(1), lit_int(2));
  Node *iff = ast_new_if(cond, block1(print_stmt(lit_str("yes"))),
                         block1(print_stmt(lit_str("no"))));
  return main_only(block1(iff));
}

/* 12: FUNEXP: print(2 * f(3)) with f(x) = x + 1     -> "8" */
static Node *t12(void) {
  Node *sum = ast_new_binop(OP_PLUS, ast_new_var("x"), lit_int(1));
  Node *f = ast_new_func_def("f", params1("x"), 1, TYPE_INT, false,
                             block1(ast_new_expr_stmt(sum)));
  Node *expr = ast_new_binop(OP_MUL, lit_int(2), call1("f", lit_int(3)));
  return with_helper(f, block1(print_stmt(expr)));
}

/* 13: recursion: fact(n) = if n < 2 then return 1 else return n*fact(n-1)
       print(fact(5))                                  -> "120" */
static Node *t13(void) {
  Node *cond = ast_new_binop(OP_LESS, ast_new_var("n"), lit_int(2));
  Node *rec = ast_new_binop(OP_MUL, ast_new_var("n"),
      call1("fact", ast_new_binop(OP_MINUS, ast_new_var("n"), lit_int(1))));
  Node *iff = ast_new_if(cond, block1(ast_new_return(lit_int(1))),
                         block1(ast_new_return(rec)));
  Node *fact = ast_new_func_def("fact", params1("n"), 1, TYPE_INT, false,
                                block1(iff));
  return with_helper(fact, block1(print_stmt(call1("fact", lit_int(5)))));
}

/* 14: var inside while body:
       var i = 0; while i < 3 do { val t = i * 2; print(t); i = i + 1 }
       -> "024"  (DEFVAR of t must not run on every iteration) */
static Node *t14(void) {
  Node *def_i = ast_new_var_def("i", true, TYPE_UNKNOWN, lit_int(0));
  Node *cond = ast_new_binop(OP_LESS, ast_new_var("i"), lit_int(3));
  Node *def_t = ast_new_var_def("t", false, TYPE_UNKNOWN,
      ast_new_binop(OP_MUL, ast_new_var("i"), lit_int(2)));
  Node *inc = ast_new_assign(
      "i", ast_new_binop(OP_PLUS, ast_new_var("i"), lit_int(1)));
  Node *loop = ast_new_while(
      cond, block3(def_t, print_stmt(ast_new_var("t")), inc));
  return main_only(block2(def_i, loop));
}

/* 15: toInt(7.9) -> "7" */
static Node *t15(void) {
  Literal l = {.type = TYPE_DOUBLE, .value.double_val = 7.9};
  return main_only(block1(print_stmt(call1("toInt", ast_new_literal(l)))));
}

/* 16: print(chr(65)) -> "A" */
static Node *t16(void) {
  return main_only(block1(print_stmt(call1("chr", lit_int(65)))));
}

/* 17: print(strLength("hello")) -> "5" */
static Node *t17(void) {
  return main_only(block1(print_stmt(call1("strLength", lit_str("hello")))));
}

typedef Node *(*test_fn)(void);
static const test_fn tests[] = {t1, t2, t3, t4, t5, t6, t7,
                                t8, t9, t10, t11, t12, t13, t14, t15, t16, t17};

int main(int argc, char **argv) {
  int n = (int)(sizeof tests / sizeof tests[0]);
  if (argc < 2) {
    fprintf(stderr, "usage: %s <1..%d>\n", argv[0], n);
    return 1;
  }
  int id = atoi(argv[1]);
  if (id < 1 || id > n) {
    fprintf(stderr, "unknown test %d\n", id);
    return 1;
  }
  Node *prog = tests[id - 1]();
  generate_code(prog);
  ast_free(prog);
  return 0;
}