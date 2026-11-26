// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: codegen.c
//
// Authors:
//   Jakub Jastrabík (xjastrj00)
//   Matej Nunhardt  (xnunham00)

#include "codegen.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

// AI usage: this file was developed in an iterative dialogue with AI
// The overall design (data stack for expressions, call convention,
// helper variables in the global frame)
// was discussed with the AI. Some functions below were
// drafted by the AI from our prompts, then reviewed, tested and corrected by us

/*
 * 1. Constants
 */

/**
 * @brief Prints an integer constant
 * @param value Value of the constant (int in IFJCODE26
 * is a 64-bit number)
 */

static void emit_int(long long value) { printf("int@%lld", value); }

/**
 * @brief Prints a boolean constant, bool@true or bool@false
 * @param value Value of the constant
 */

static void emit_bool(bool value) {
  printf("bool@%s", value ? "true" : "false");
}

/**
 * @brief Prints the nil constant, used for the Unit value ()
 */
static void emit_nil(void) { printf("nil@nil"); }

/**
 * @brief Prints a string constant
 *
 * Characters 0-32, '#' and '\' must be written as an escape sequence \xyz
 * with a 3-digit decimal ASCII code
 *
 * @param str Value of the constant
 */
static void emit_string(const char *str) {
  printf("string@");
  for (size_t i = 0; str[i] != '\0'; i++) {
    unsigned char c = (unsigned char)str[i];
    if (c <= 32 || c == 35 || c == 92) {
      printf("\\%03d", c);
    } else {
      putchar(c);
    }
  }
}

/*
2. Labels and jumps
*/

// counter for generating unique IDs of labels
static int label_counter = 0;
// return type of the function whose code is being generated
static DataType current_ret_type = TYPE_UNKNOWN;

/**
 * @brief Generates a new unique ID for label
 * @return New ID
 */

static int codegen_next_label_id(void) { return label_counter++; }

/**
 * @brief Generates the instruction LABEL with the given ID
 * @param label_id Unique ID of the label
 */
static void emit_label(int label_id) { printf("LABEL $L%d\n", label_id); }

/**
 * @brief Generates the label of a function
 * @param name Name of the function
 */
static void emit_func_label(const char *name) {
  printf("LABEL $fn_%s\n", name);
}

/**
 * @brief Generates an unconditional jump
 * @param label_id ID of the target label
 */
static void emit_jump(int label_id) { printf("JUMP $L%d\n", label_id); }

/**
 * @brief Generates a conditional jump if two operands are equal
 * @param label_id ID of the target label
 * @param op1 First operand
 * @param op2 Second operand
 */
static void emit_jump_if_eq(int label_id, const char *op1, const char *op2) {
  if (label_id >= 0 && op1 != NULL && op2 != NULL) {
    printf("JUMPIFEQ $L%d %s %s\n", label_id, op1, op2);
  }
}

/*
 * 3. Program prologue
 */

/**
 * @brief Generates the mandatory IFJcode26 program header
 */
static void emit_prologue(void) { printf(".IFJcode26\n"); }

/*
 * 4. Built-in functions
 */

/**
 * @brief Generates code that prints a value
 * @param term The operand to be printed
 */
static void emit_builtin_print(const char *term) {
  if (term != NULL) {
    printf("WRITE %s\n", term);
  }
}

/**
 * @brief Generates code for the length of a string
 * @param dst Destination variable where the length will be stored
 * @param src Source string
 */
static void emit_builtin_length(const char *dst, const char *src) {
  if (dst != NULL && src != NULL) {
    printf("STRLEN %s %s\n", dst, src);
  }
}

/**
 * @brief Generates code that reads a value from the standard input
 * @param dst Destination variable where the read value will be stored
 * @param type The expected data type (int, float, string or bool)
 */
static void emit_builtin_read(const char *dst, const char *type) {
  if (dst != NULL && type != NULL) {
    printf("READ %s %s\n", dst, type);
  }
}

/**
 * @brief Generates code for the ord function (character to ASCII code)
 * @param dst Destination variable to store the code of the character
 * @param src Source string
 * @param idx Index of the character
 */
static void emit_builtin_ord(const char *dst, const char *src,
                             const char *idx) {
  if (dst != NULL && src != NULL && idx != NULL) {
    printf("STRI2INT %s %s %s\n", dst, src, idx);
  }
}

/**
 * @brief Generates code for the chr function (ASCII code to character)
 * @param dst Destination variable
 * @param char_code Integer representing the ASCII code
 */
static void emit_builtin_chr(const char *dst, const char *char_code) {
  if (dst != NULL && char_code != NULL) {
    printf("INT2CHAR %s %s\n", dst, char_code);
  }
}

/**
 * @brief Generates code that converts float to an integer
 * @param dst Destination variable
 * @param src Source float
 */
static void emit_builtin_float2int(const char *dst, const char *src) {
  if (dst != NULL && src != NULL) {
    printf("FLOAT2INT %s %s\n", dst, src);
  }
}

/*
 * 5. Stack instructions for expressions
 */

/**
 * @brief Generates ADDS: pops two numbers, pushes their sum
 */
static void emit_adds(void) { printf("ADDS\n"); }

/**
 * @brief Generates SUBS: pops b, then a, pushes a - b
 */
static void emit_subs(void) { printf("SUBS\n"); }

/**
 * @brief Generates MULS: pops two numbers, pushes their product
 */
static void emit_muls(void) { printf("MULS\n"); }

/**
 * @brief Generates DIVS: pops b, then a, pushes the float division a / b
 */
static void emit_divs(void) { printf("DIVS\n"); }

/**
 * @brief Generates IDIVS: pops b, then a, pushes the integer division a / b
 */
static void emit_idivs(void) { printf("IDIVS\n"); }

/**
 * @brief Generates LTS: pops b, then a, pushes a < b as a bool
 */
static void emit_lts(void) { printf("LTS\n"); }

/**
 * @brief Generates GTS: pops b, then a, pushes a > b as a bool
 */
static void emit_gts(void) { printf("GTS\n"); }

/**
 * @brief Generates EQS: pops two values, pushes whether they are equal
 */
static void emit_eqs(void) { printf("EQS\n"); }

/**
 * @brief Generates NOTS: pops a bool and pushes its negation
 */
static void emit_nots(void) { printf("NOTS\n"); }

/**
 * @brief Generates INT2FLOATS: converts the top of the stack from Int to Double
 */
static void emit_int2floats(void) { printf("INT2FLOATS\n"); }

/*
 * 6. Frame and calls
 */

/**
 * @brief Generates code to create a temporary frame
 */
static void emit_createframe(void) { printf("CREATEFRAME\n"); }

/**
 * @brief Generates code to push the temporary frame to the frame stack
 */
static void emit_pushframe(void) { printf("PUSHFRAME\n"); }

/**
 * @brief Generates code to pop the local frame back to the temporary frame
 */
static void emit_popframe(void) { printf("POPFRAME\n"); }

/**
 * @brief Generates code to call a function
 * @param func_label Name of the function, the label is $fn_<name>
 */
static void emit_call(const char *func_label) {
  if (func_label != NULL) {
    printf("CALL $fn_%s\n", func_label);
  }
}

/**
 * @brief Generates code to return from a function
 */
static void emit_return(void) { printf("RETURN\n"); }

/**
 * @brief Defines global helper variables used by the generated code
 */
static void emit_global_helpers(void) {
  printf("DEFVAR GF@__ch\n");
  printf("DEFVAR GF@__i\n");
  printf("DEFVAR GF@__type\n");
  printf("DEFVAR GF@__tmp\n");
  printf("DEFVAR GF@__cond\n");
  printf("DEFVAR GF@__print_val\n");
  printf("DEFVAR GF@__result\n");
  printf("DEFVAR GF@__arg\n");
  printf("DEFVAR GF@__arg1\n");
  printf("DEFVAR GF@__arg2\n");
  printf("DEFVAR GF@__arg3\n");
  printf("DEFVAR GF@__start\n");
  printf("DEFVAR GF@__end\n");
  printf("DEFVAR GF@__src\n");
  printf("DEFVAR GF@__idx\n");
  printf("DEFVAR GF@__code\n");
}

/*
 *  7. Functions
 */

/**
 * @brief Defines all local variables of a function body in advance
 *
 * DEFVAR inside a loop would fail on the second iteration (error 52)
 * all variables are defined at the start of the function
 * @note AI (Claude): prompt "collect all DEFVAR of a function to its start"
 *
 * @param node Statement or block to search for variable definition
 */
static void collect_vars(Node *node) {
  if (node == NULL) {
    return;
  }
  switch (node->kind) {
  case NODE_BLOCK:
    for (size_t i = 0; i < node->data.block.statements.count; i++) {
      collect_vars(node->data.block.statements.items[i]);
    }
    break;
  case NODE_VAR_DEF:
    printf("DEFVAR LF@%s\n", node->data.var_def.name);
    break;
  case NODE_IF:
    collect_vars(node->data.if_stmt.then_branch);
    collect_vars(node->data.if_stmt.else_branch);
    break;
  case NODE_WHILE:
    collect_vars(node->data.while_stmt.body);
    break;
  default:
    break;
  }
}

/**
 * @brief Generates the body of a function and leaves its result on the stack
 *
 * The value of the last expression statement is the return value of the
 * function
 * Function of type Unit always returns nil
 *
 * @param body Body of the function
 */
static void gen_function_body(Node *body) {
  if (body->kind != NODE_BLOCK) {
    // the body is a single expression, its value is the result
    generate_code(body);
  } else {
    NodeList *st = &body->data.block.statements;
    if (st->count == 0) {
      printf("PUSHS nil@nil\n");
    } else {
      for (size_t i = 0; i + 1 < st->count; i++) {
        generate_code(st->items[i]);
      }
      Node *last = st->items[st->count - 1];
      if (last->kind == NODE_EXPR_STMT) {
        generate_code(last->data.expr_stmt.expr);
      } else {
        generate_code(last);
        printf("PUSHS nil@nil\n");
      }
    }
  }
  // a function of type Unit always returns nil, also for a single expression
  if (current_ret_type == TYPE_UNIT) {
    printf("POPS GF@__tmp\n");
    printf("PUSHS nil@nil\n");
  }
}

/*
 * 8. Public interface
 */

void generate_code(Node *node) {
  if (node == NULL)
    return;

  switch (node->kind) {
  case NODE_PROGRAM: {
    emit_prologue();
    emit_global_helpers();

    const char *main_name = NULL;
    for (size_t i = 0; i < node->data.program.functions.count; i++) {
      Node *f = node->data.program.functions.items[i];
      if (f->data.func_def.is_main) {
        main_name = f->data.func_def.name;
      }
    }
    if (main_name != NULL) {
      emit_call(main_name);
      printf("EXIT int@0\n");
    }
    for (size_t i = 0; i < node->data.program.functions.count; i++) {
      generate_code(node->data.program.functions.items[i]);
    }
    break;
  }

  case NODE_BLOCK: {
    for (size_t i = 0; i < node->data.block.statements.count; i++) {
      generate_code(node->data.block.statements.items[i]);
    }
    break;
  }

  case NODE_CALL: {
    if (strcmp(node->data.call.name, "print") == 0) {
      for (size_t i = 0; i < node->data.call.args.count; i++) {
        int label_plain = codegen_next_label_id();
        int label_end = codegen_next_label_id();
        generate_code(node->data.call.args.items[i]);
        printf("POPS GF@__print_val\n");

        printf("TYPE GF@__type GF@__print_val\n");
        printf("JUMPIFNEQ $L%d GF@__type string@nil\n", label_plain);
        emit_builtin_print("string@()");
        emit_jump(label_end);

        emit_label(label_plain);
        emit_builtin_print("GF@__print_val");

        emit_label(label_end);
      }
      printf("PUSHS nil@nil\n");
      break;
    }

    else if (strcmp(node->data.call.name, "strLength") == 0) {
      generate_code(node->data.call.args.items[0]);
      printf("POPS GF@__arg1\n");

      emit_builtin_length("GF@__result", "GF@__arg1");
      printf("PUSHS GF@__result\n");
      break;
    }

    else if (strcmp(node->data.call.name, "readInt") == 0) {
      // READ returns nil on a bad input or EOF, readInt returns 0 then
      int label_ok = codegen_next_label_id();
      emit_builtin_read("GF@__result", "int");
      printf("JUMPIFNEQ $L%d GF@__result nil@nil\n", label_ok);
      printf("MOVE GF@__result int@0\n");
      emit_label(label_ok);
      printf("PUSHS GF@__result\n");
      break;
    }

    else if (strcmp(node->data.call.name, "readDouble") == 0) {
      // READ returns nil on a bad input or EOF, readDouble returns 0.0 then
      int label_ok = codegen_next_label_id();
      emit_builtin_read("GF@__result", "float");
      printf("JUMPIFNEQ $L%d GF@__result nil@nil\n", label_ok);
      printf("MOVE GF@__result float@0x0p+0\n");
      emit_label(label_ok);
      printf("PUSHS GF@__result\n");
      break;
    }

    else if (strcmp(node->data.call.name, "readLine") == 0) {
      // READ returns nil on a bad input or EOF, readLine returns an empty
      // string then
      int label_ok = codegen_next_label_id();
      emit_builtin_read("GF@__result", "string");
      printf("JUMPIFNEQ $L%d GF@__result nil@nil\n", label_ok);
      printf("MOVE GF@__result string@\n");
      emit_label(label_ok);
      printf("PUSHS GF@__result\n");
      break;
    }

    else if (strcmp(node->data.call.name, "readBoolean") == 0) {
      emit_builtin_read("GF@__result", "bool");
      printf("PUSHS GF@__result\n");
      break;
    }

    else if (strcmp(node->data.call.name, "subStr") == 0) {
      int label_bad = codegen_next_label_id();
      int label_loop = codegen_next_label_id();
      int label_done = codegen_next_label_id();

      generate_code(node->data.call.args.items[0]);
      generate_code(node->data.call.args.items[1]);
      generate_code(node->data.call.args.items[2]);
      printf("POPS GF@__end\n");
      printf("POPS GF@__start\n");
      printf("POPS GF@__src\n");
      // start <0
      printf("LT GF@__cond GF@__start int@0\n");
      emit_jump_if_eq(label_bad, "GF@__cond", "bool@true");
      // end <0
      printf("LT GF@__cond GF@__end int@0\n");
      emit_jump_if_eq(label_bad, "GF@__cond", "bool@true");
      // start > end
      printf("GT GF@__cond GF@__start GF@__end\n");
      emit_jump_if_eq(label_bad, "GF@__cond", "bool@true");

      emit_builtin_length("GF@__arg", "GF@__src");
      // start >= length
      printf("LT GF@__cond GF@__start GF@__arg\n");
      emit_jump_if_eq(label_bad, "GF@__cond", "bool@false");

      // end > length
      printf("GT GF@__cond GF@__end GF@__arg\n");
      emit_jump_if_eq(label_bad, "GF@__cond", "bool@true");

      printf("MOVE GF@__result string@\n");
      printf("MOVE GF@__i GF@__start\n");

      emit_label(label_loop);
      emit_jump_if_eq(label_done, "GF@__i", "GF@__end");
      printf("GETCHAR GF@__ch GF@__src GF@__i\n");
      printf("CONCAT GF@__result GF@__result GF@__ch\n");
      printf("ADD GF@__i GF@__i int@1\n");
      emit_jump(label_loop);

      emit_label(label_bad);
      printf("EXIT int@40\n");

      emit_label(label_done);
      printf("PUSHS GF@__result\n");
      break;
    }

    else if (strcmp(node->data.call.name, "ord") == 0) {
      int label_bad = codegen_next_label_id();
      int label_end = codegen_next_label_id();
      generate_code(node->data.call.args.items[0]);
      generate_code(node->data.call.args.items[1]);
      printf("POPS GF@__idx\n");
      printf("POPS GF@__src\n");

      printf("LT GF@__cond GF@__idx int@0\n");
      emit_jump_if_eq(label_bad, "GF@__cond", "bool@true");

      emit_builtin_length("GF@__arg", "GF@__src");
      printf("LT GF@__cond GF@__idx GF@__arg\n");
      emit_jump_if_eq(label_bad, "GF@__cond", "bool@false");

      emit_builtin_ord("GF@__result", "GF@__src", "GF@__idx");
      emit_jump(label_end);

      emit_label(label_bad);
      printf("MOVE GF@__result int@-1\n");

      emit_label(label_end);
      printf("PUSHS GF@__result\n");
      break;
    }

    else if (strcmp(node->data.call.name, "chr") == 0) {
      generate_code(node->data.call.args.items[0]);
      printf("POPS GF@__code\n");

      emit_builtin_chr("GF@__result", "GF@__code");
      printf("PUSHS GF@__result\n");
      break;
    }

    else if (strcmp(node->data.call.name, "toInt") == 0) {
      generate_code(node->data.call.args.items[0]);
      printf("POPS GF@__arg\n");
      emit_builtin_float2int("GF@__result", "GF@__arg");
      printf("PUSHS GF@__result\n");
      break;
    }

    else if (strcmp(node->data.call.name, "toStr") == 0) {
      Node *arg = node->data.call.args.items[0];
      generate_code(arg);

      // the conversion depends on the type of the argument

      switch (arg->type) {
      case TYPE_INT:
        printf("INT2STRS\n");
        break;
      case TYPE_DOUBLE:
        // FLOAT2STR uses the format %.2f, as toStr requires
        printf("FLOAT2STRS\n");
        break;
      case TYPE_STRING:
        // already a string
        break;
      case TYPE_BOOL: {
        // IFJcode26 has no bool to string conversion, choose the text by a jump
        int label_true = codegen_next_label_id();
        int label_end = codegen_next_label_id();
        printf("POPS GF@__arg\n");
        emit_jump_if_eq(label_true, "GF@__arg", "bool@true");
        printf("PUSHS string@false\n");
        emit_jump(label_end);
        emit_label(label_true);
        printf("PUSHS string@true\n");
        emit_label(label_end);
        break;
      }
      case TYPE_UNIT:
        // Unit is printed as "()"
        printf("POPS GF@__tmp\n");
        printf("PUSHS string@()\n");
        break;
      default:
        break;
      }
      break;
    }

    else if (strcmp(node->data.call.name, "$floor") == 0) {
      int label_ok = codegen_next_label_id();
      generate_code(node->data.call.args.items[0]);
      printf("POPS GF@__arg\n");
      printf("FLOAT2INT GF@__tmp GF@__arg\n");
      printf("INT2FLOAT GF@__result GF@__tmp\n");
      // truncated value above the original means it was negative: subtract 1
      printf("GT GF@__cond GF@__result GF@__arg\n");
      emit_jump_if_eq(label_ok, "GF@__cond", "bool@false");
      printf("SUB GF@__result GF@__result float@0x1p+0\n");
      emit_label(label_ok);
      printf("PUSHS GF@__result\n");
      break;
    }

    // user function: arguments go on the data stack from left to right
    for (size_t i = 0; i < node->data.call.args.count; i++) {
      generate_code(node->data.call.args.items[i]);
    }
    emit_call(node->data.call.name);
    break;
  }

  case NODE_FUNC_DEF: {
    current_ret_type = node->data.func_def.return_type;
    emit_func_label(node->data.func_def.name);
    emit_createframe();
    emit_pushframe();
    collect_vars(node->data.func_def.body);

    // arguments are on the stack in reverse order, last one is on top
    for (size_t i = node->data.func_def.param_count; i > 0; i--) {
      const char *p = node->data.func_def.params[i - 1].name;
      printf("DEFVAR LF@%s\n", p);
      printf("POPS LF@%s\n", p);
    }

    gen_function_body(node->data.func_def.body);
    emit_popframe();
    emit_return();
    break;
  }
  case NODE_VAR_DEF: {
    if (node->data.var_def.init != NULL) {
      generate_code(node->data.var_def.init);

      printf("POPS LF@%s\n", node->data.var_def.name);
    }
    break;
  }

  case NODE_ASSIGN: {
    generate_code(node->data.assign.value);

    printf("POPS LF@%s\n", node->data.assign.name);

    break;
  }

  case NODE_IF: {
    int label_else = codegen_next_label_id();
    int label_end = codegen_next_label_id();

    generate_code(node->data.if_stmt.cond);
    printf("POPS GF@__cond\n");

    emit_jump_if_eq(label_else, "GF@__cond", "bool@false");

    generate_code(node->data.if_stmt.then_branch);

    emit_jump(label_end);

    emit_label(label_else);

    if (node->data.if_stmt.else_branch != NULL) {
      generate_code(node->data.if_stmt.else_branch);
    }

    emit_label(label_end);
    break;
  }

  case NODE_WHILE: {
    int label_start = codegen_next_label_id();
    int label_end = codegen_next_label_id();

    emit_label(label_start);

    generate_code(node->data.while_stmt.cond);

    printf("POPS GF@__cond\n");

    emit_jump_if_eq(label_end, "GF@__cond", "bool@false");

    generate_code(node->data.while_stmt.body);

    emit_jump(label_start);

    emit_label(label_end);

    break;
  }
  case NODE_RET: {
    if (node->data.ret.value != NULL) {
      generate_code(node->data.ret.value);
    } else {
      printf("PUSHS nil@nil\n");
    }
    if (current_ret_type == TYPE_UNIT) {
      printf("POPS GF@__tmp\n");
      printf("PUSHS nil@nil\n");
    }
    emit_popframe();
    emit_return();

    break;
  }

  case NODE_EXPR_STMT: {
    // value of the expression is not used, throw it away
    generate_code(node->data.expr_stmt.expr);
    printf("POPS GF@__tmp\n");
    break;
  }

  case NODE_BINOP: {

    // BOOLTHEN: && is short-circuit, the right side is skipped if left is false
    if (node->data.binop.op == OP_AND) {
      int label_false = codegen_next_label_id();
      int label_end = codegen_next_label_id();
      generate_code(node->data.binop.left);
      printf("POPS GF@__cond\n");
      emit_jump_if_eq(label_false, "GF@__cond", "bool@false");
      generate_code(node->data.binop.right);
      emit_jump(label_end);
      emit_label(label_false);
      printf("PUSHS bool@false\n");
      emit_label(label_end);
      break;
    }

    // BOOLTHEN: || is short-circuit, the right side is skipped if left is true
    if (node->data.binop.op == OP_OR) {
      int label_true = codegen_next_label_id();
      int label_end = codegen_next_label_id();

      generate_code(node->data.binop.left);
      printf("POPS GF@__cond\n");
      emit_jump_if_eq(label_true, "GF@__cond", "bool@true");
      generate_code(node->data.binop.right);
      emit_jump(label_end);
      emit_label(label_true);
      printf("PUSHS bool@true\n");
      emit_label(label_end);
      break;
    }

    generate_code(node->data.binop.left);
    generate_code(node->data.binop.right);

    switch (node->data.binop.op) {
    case OP_PLUS:
      // String + String: CONCAT has no stack version, so the operands are
      // popped into helper variables first
      if (node->type == TYPE_STRING) {
        printf("POPS GF@__arg2\n");
        printf("POPS GF@__arg1\n");
        printf("CONCAT GF@__result GF@__arg1 GF@__arg2\n");
        printf("PUSHS GF@__result\n");
      } else {
        emit_adds();
      }
      break;
    case OP_MINUS:
      emit_subs();
      break;
    case OP_MUL:
      emit_muls();
      break;
    case OP_DIV:
      // Int / Int is integer division, otherwise the float division
      if (node->type == TYPE_INT) {
        emit_idivs();
      } else {
        emit_divs();
      }
      break;
    case OP_LESS:
      emit_lts();
      break;
    // IFJCODE26 has no LE, GE and NE: a <= b is !(a > b)
    case OP_LESS_EQ:
      emit_gts();
      emit_nots();
      break;
    case OP_GREATER:
      emit_gts();
      break;
    case OP_GREATER_EQ:
      emit_lts();
      emit_nots();
      break;
    case OP_EQUAL:
      emit_eqs();
      break;
    case OP_NOT_EQUAL:
      emit_eqs();
      emit_nots();
      break;
    default:
      break;
    }
    break;
  }
  case NODE_UNOP: {
    switch (node->data.unop.op) {
    case OP_NOT:
      generate_code(node->data.unop.operand);
      emit_nots();
      break;
    case OP_NEG:
      // -x is computed as 0 - x, zero has type of x
      if (node->type == TYPE_DOUBLE) {
        printf("PUSHS float@0x0p+0\n");
      } else {
        printf("PUSHS int@0\n");
      }
      generate_code(node->data.unop.operand);
      emit_subs();
      break;
    // implicit Int to Double conversion, added by the semantic analysis
    // where Double is expected (e.g. 1 + 1.5)
    case OP_INT2FLOAT:
      generate_code(node->data.unop.operand);
      emit_int2floats();
      break;
    default:
      break;
    }

    break;
  }
  case NODE_VAR: {
    printf("PUSHS LF@%s\n", node->data.var.name);
    break;
  }

  case NODE_LITERAL: {

    Literal lit = node->data.literal.lit;
    printf("PUSHS ");

    switch (lit.type) {
    case TYPE_INT:
      emit_int(lit.value.int_val);
      break;
    case TYPE_DOUBLE:
      printf("float@%a", lit.value.double_val);
      break;
    case TYPE_STRING:
      emit_string(lit.value.string_val);
      break;
    case TYPE_BOOL:
      emit_bool(lit.value.bool_val);
      break;
    case TYPE_UNIT:
      emit_nil();
      break;
    default:
      break;
    }
    printf("\n");
    break;
  }
  }
}