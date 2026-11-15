// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: test_symtable.c
//
// Authors:
//   Matej Nunhardt (xnunham00)

// AI-generated code:
// Prompt: "Write unit tests in C for my symbol table. Use a CHECK macro that
// prints OK or FAIL and counts the results. Test create and destroy, insert
// and lookup, a duplicate name in the same scope, shadowing in a nested scope,
// scope_pop and lookup_current, insert_global from a nested scope, 1000
// inserts to test the hash table resize, and destroy with non-empty scopes
// (checked with valgrind)."
// (+ attached symtable.h and symtable.c)

#include "symtable.h"
#include <stdio.h>
#include <stdlib.h>

static int passed = 0; // number of passed checks
static int failed = 0; // number of failed checks

/**
 * @brief Checks a condition, prints OK or FAIL and counts the result
 *
 * do { } while (0) makes the macro behave like a single statement.
 */
#define CHECK(cond, msg)                                                       \
  do {                                                                         \
    if (cond) {                                                                \
      passed++;                                                                \
      printf("  OK    %s\n", msg);                                             \
    } else {                                                                   \
      failed++;                                                                \
      printf("  FAIL  %s  (line %d)\n", msg, __LINE__);                        \
    }                                                                          \
  } while (0)

/**
 * @brief Creates a variable symbol
 * @param type Type of the variable
 * @param is_mutable True for var, false for val
 * @return Variable symbol
 */
static Symbol make_var(DataType type, bool is_mutable) {
  Symbol s;
  s.kind = SYM_VARIABLE;
  s.info.var.type = type;
  s.info.var.is_mutable = is_mutable;
  s.info.var.unique_name = NULL;
  return s;
}

/**
 * @brief Creates a function symbol with all parameters of type Int
 * @param ret Return type
 * @param param_count Number of parameters
 * @return Function symbol, param_types is allocated with malloc, because
 *         symbol_free in the symbol table frees it
 */
static Symbol make_func(DataType ret, size_t param_count) {
  Symbol s;
  s.kind = SYM_FUNCTION;
  s.info.func.return_type = ret;
  s.info.func.param_count = param_count;
  s.info.func.param_types = NULL;
  if (param_count > 0) {
    s.info.func.param_types = malloc(param_count * sizeof(DataType));
    for (size_t i = 0; i < param_count; i++) {
      s.info.func.param_types[i] = TYPE_INT;
    }
  }
  s.info.func.is_defined = true;
  s.info.func.is_main = false;
  return s;
}

/**
 * @brief Test 1: an empty symbol table can be created and destroyed
 */
static void test_create_destroy(void) {
  printf("[1] create + destroy\n");
  Symtable *st = symtable_create();
  CHECK(st != NULL, "symtable_create returns non-NULL");
  symtable_destroy(st);
}

/**
 * @brief Tests 2-3: an inserted symbol is found, a missing one is not
 */
static void test_insert_lookup(void) {
  printf("[2-3] insert + lookup\n");
  Symtable *st = symtable_create();

  Symbol *ins = symtable_insert(st, "a", make_var(TYPE_INT, true));
  CHECK(ins != NULL, "insert 'a' succeeds");

  Symbol *found = symtable_lookup(st, "a");
  CHECK(found == ins, "lookup 'a' returns the inserted symbol");
  CHECK(found != NULL && found->kind == SYM_VARIABLE, "'a' is a variable");
  CHECK(found != NULL && found->info.var.type == TYPE_INT, "'a' has type int");
  CHECK(found != NULL && found->info.var.is_mutable, "'a' is mutable");

  CHECK(symtable_lookup(st, "missing") == NULL, "lookup of missing name is NULL");

  symtable_destroy(st);
}

/**
 * @brief Test 4: a second symbol with the same name in one scope is refused
 */
static void test_duplicate(void) {
  printf("[4] duplicate in same scope\n");
  Symtable *st = symtable_create();

  CHECK(symtable_insert(st, "a", make_var(TYPE_INT, false)) != NULL,
        "first insert 'a' succeeds");
  CHECK(symtable_insert(st, "a", make_var(TYPE_STRING, false)) == NULL,
        "second insert 'a' in same scope returns NULL");

  Symbol *found = symtable_lookup(st, "a");
  CHECK(found != NULL && found->info.var.type == TYPE_INT,
        "original 'a' (int) is kept");

  symtable_destroy(st);
}

/**
 * @brief Tests 5-7: shadowing in a nested scope, scope_pop, lookup_current
 */
static void test_shadowing(void) {
  printf("[5-7] shadowing, scope_pop, lookup_current\n");
  Symtable *st = symtable_create();

  // global scope: a (int), outer_only
  symtable_insert(st, "a", make_var(TYPE_INT, false));
  symtable_insert(st, "outer_only", make_var(TYPE_BOOL, false));

  // nested scope: a (string) shadows the outer a
  symtable_scope_push(st);
  CHECK(symtable_insert(st, "a", make_var(TYPE_STRING, false)) != NULL,
        "insert 'a' in inner scope succeeds (shadowing)");

  Symbol *found = symtable_lookup(st, "a");
  CHECK(found != NULL && found->info.var.type == TYPE_STRING,
        "lookup 'a' in inner scope returns inner (string)");

  CHECK(symtable_lookup(st, "outer_only") != NULL,
        "lookup finds a name from the outer scope");
  CHECK(symtable_lookup_current(st, "outer_only") == NULL,
        "lookup_current does not see the outer scope");

  // after closing the nested scope the outer a is visible again
  symtable_scope_pop(st);

  found = symtable_lookup(st, "a");
  CHECK(found != NULL && found->info.var.type == TYPE_INT,
        "after scope_pop, 'a' is the outer one (int)");

  symtable_scope_pop(st); // popping the global scope must do nothing
  CHECK(symtable_lookup(st, "a") != NULL,
        "scope_pop on global scope does nothing");

  symtable_destroy(st);
}

/**
 * @brief Test 8: insert_global from a nested scope stores into scope 0
 */
static void test_insert_global(void) {
  printf("[8] insert_global from nested scope\n");
  Symtable *st = symtable_create();

  symtable_scope_push(st);
  symtable_scope_push(st);

  Symbol *f = symtable_insert_global(st, "f", make_func(TYPE_INT, 2));
  CHECK(f != NULL, "insert_global 'f' succeeds");
  CHECK(symtable_lookup_current(st, "f") == NULL,
        "'f' is not in the current (inner) scope");

  symtable_scope_pop(st);
  symtable_scope_pop(st);

  Symbol *found = symtable_lookup_current(st, "f");
  CHECK(found == f, "'f' is in the global scope");
  CHECK(found != NULL && found->kind == SYM_FUNCTION, "'f' is a function");
  CHECK(found != NULL && found->info.func.param_count == 2, "'f' has 2 params");

  symtable_destroy(st);
}

/**
 * @brief Test 9: many symbols in one scope, the hash table must grow
 */
static void test_many(void) {
  printf("[9] 1000 inserts (hashtable resize)\n");
  Symtable *st = symtable_create();
  char name[32];
  bool all_inserted = true;
  bool all_found = true;

  for (int i = 0; i < 1000; i++) {
    snprintf(name, sizeof name, "v%d", i);
    if (symtable_insert(st, name, make_var(TYPE_INT, false)) == NULL) {
      all_inserted = false;
    }
  }
  CHECK(all_inserted, "all 1000 inserts succeed");

  // the name buffer was reused, so this also checks that the hash table
  // copies the keys
  for (int i = 0; i < 1000; i++) {
    snprintf(name, sizeof name, "v%d", i);
    if (symtable_lookup(st, name) == NULL) {
      all_found = false;
    }
  }
  CHECK(all_found, "all 1000 names are found");
  CHECK(symtable_lookup(st, "v1000") == NULL, "'v1000' is not found");

  symtable_destroy(st);
}

/**
 * @brief Test 10: destroy frees all scopes and symbols, checked by valgrind
 */
static void test_destroy_nonempty(void) {
  printf("[10] destroy with non-empty scopes (check with valgrind)\n");
  Symtable *st = symtable_create();

  symtable_insert(st, "main", make_func(TYPE_UNIT, 0));
  symtable_insert(st, "g", make_func(TYPE_STRING, 3));
  symtable_insert(st, "x", make_var(TYPE_DOUBLE, true));

  symtable_scope_push(st);
  symtable_insert(st, "y", make_var(TYPE_INT, false));
  symtable_insert(st, "h", make_func(TYPE_BOOL, 1));

  symtable_scope_push(st);
  symtable_insert(st, "z", make_var(TYPE_STRING, true));

  // the scopes are not popped, destroy must free them all
  symtable_destroy(st);
  CHECK(true, "destroy finished (valgrind must report 0 leaks)");
}

int main(void) {
  test_create_destroy();
  test_insert_lookup();
  test_duplicate();
  test_shadowing();
  test_insert_global();
  test_many();
  test_destroy_nonempty();

  printf("\n%d passed, %d failed\n", passed, failed);
  return failed == 0 ? 0 : 1;
}