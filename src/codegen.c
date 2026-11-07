// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: codegen.h
//
// Authors:
//	 Jakub Jastrabík (xjastrj00)
//   Matej Nunhardt  (xnunham00)

#include "codegen.h"
#include <stdio.h>

// 1. Constants
void emit_int(long long value) { // long long - spec.section 7.3 : "int in
                                 // ifjcode26 repreents 64bit number"
  printf("int@%lld", value);
}
void emit_bool(bool value) { printf("bool@%s", value ? "true" : "false"); }

void emit_nil(void) { printf("nil@nil"); }

// char. 0-32 , '#' '\' must be written as \xyz , 3-digit desimal ASCII code,
// IFJcode26 spec.section 7.3
void emit_string(const char *str) {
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
2. Labels
*/

// variable for generating unique IDs of Labels
static int label_counter = 0;

int codegen_next_label_id(void){
    return label_counter++;
}

void emit_label(int label_id){
    printf("LABEL $%d\n", label_id);
}


void emit_jump(int label_id){
  printf("JUMP $%d\n", label_id);
}


void emit_jump_if_eq(int label_id, const char *op1, const char *op2){
    if (label_id >=0 && op1 != NULL && op2 !=NULL){
        printf("JUMPIFEQ $%d %s %s \n", label_id, op1, op2);
    }
 }
/*
3. Program prologue and epilogue

*/

void emit_prologue(void){
  printf(".IFJcode26\n");
}

void emit_epilogue(void){

}

/*
4. Build-in funcs

*/

void emit_builtin_print(const char *term){
  if (term !=NULL){
    printf("WRITE %s\n", term);
  }
}

void emit_builtin_length(const char *dst, const char *src){
    if (dst !=NULL && src != NULL){
        printf("STRLEN %s %s \n", dst, src);
    }
}

void emit_builtin_read(const char *dst, const char *type){
    if (dst != NULL && type != NULL) {
        printf("READ %s %s\n", dst, type);
    }
}

void emit_builtin_substring(const char *dst, const char *src, const char *start, const char *end){
    if (dst != NULL && src != NULL && start != NULL && end != NULL) {
        printf("SUBSTR %s %s %s %s\n", dst, src, start, end);
    }
}


void emit_builtin_ord(const char *dst, const char *src, const char *idx){
    if (dst != NULL && src != NULL && idx != NULL) {
        printf("STRI2INT %s %s %s\n", dst, src, idx);
    }
}

void emit_builtin_chr(const char *dst, const char *char_code){
    if (dst != NULL && char_code != NULL) {
        printf("INT2STR %s %s\n", dst, char_code);
    }
}

void emit_builtin_int2float(const char *dst, const char *src){
    if (dst != NULL && src != NULL) {
        printf("INT2FLOAT %s %s\n", dst, src);
    }
}

void emit_builtin_float2int(const char *dst, const char *src){
    if (dst != NULL && src != NULL) {
        printf("FLOAT2INT %s %s\n", dst, src);
    }
}

void emit_builtin_int2string(const char *dst, const char *src){
    if (dst != NULL && src != NULL) {
        printf("INT2STR %s %s\n", dst, src);
    }
}

/*
5. Expressions

*/

void emit_add(const char *dst, const char *op1, const char *op2){
    if (dst != NULL && op1 != NULL && op2 != NULL) {
        printf("ADD %s %s %s\n", dst, op1, op2);
    }
}

void emit_sub(const char *dst, const char *op1, const char *op2){
    if (dst != NULL && op1 != NULL && op2 != NULL) {
        printf("SUB %s %s %s\n", dst, op1, op2);
    }
}

void emit_mul(const char *dst, const char *op1, const char *op2){
    if (dst != NULL && op1 != NULL && op2 != NULL) {
        printf("MUL %s %s %s\n", dst, op1, op2);
    }
}

void emit_div(const char *dst, const char *op1, const char *op2){
    if (dst != NULL && op1 != NULL && op2 != NULL) {
        printf("DIV %s %s %s\n", dst, op1, op2);
    }
}

void emit_lt(const char *dst, const char *op1, const char *op2){
    if (dst != NULL && op1 != NULL && op2 != NULL) {
        printf("LT %s %s %s\n", dst, op1, op2);
    }
}

void emit_gt(const char *dst, const char *op1, const char *op2){
    if (dst != NULL && op1 != NULL && op2 != NULL) {
        printf("GT %s %s %s\n", dst, op1, op2);
    }
}

void emit_eq(const char *dst, const char *op1, const char *op2){
    if (dst != NULL && op1 != NULL && op2 != NULL) {
        printf("EQ %s %s %s\n", dst, op1, op2);
    }
}



/*
6. Statements

*/

/*
7. Functions

*/

/*
8. Public interface

*/

void emit_defvar(const char *var){
    if (var != NULL) {
        printf("DEFVAR %s\n", var);
    }
}

void emit_move(const char *dst, const char *src){
    if (dst != NULL && src != NULL) {
        printf("MOVE %s %s\n", dst, src);
    }
}

void emit_createframe(void){
    printf("CREATEFRAME\n");
}

void emit_pushframe(void){
    printf("PUSHFRAME\n");
}

void emit_popframe(void){
    printf("POPFRAME\n");
}

void emit_call(const char *func_label) {
    if (func_label != NULL) {
        printf("CALL %s\n", func_label);
    }
}

void emit_return(void) {
    printf("RETURN\n");
}