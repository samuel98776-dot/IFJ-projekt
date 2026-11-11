// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: codegen.h
//
// Authors:
//	Jakub Jastrabík (xjastrj00)
//   Matej Nunhardt  (xnunham00)


#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdbool.h>
#include <stdio.h>
#include "ast.h"
#include <string.h>
#include "error.h"
#include <stdlib.h>

void emit_int(long long value); // TODO:make static in codegen.c and remove from
                                // header(now only for testing)
void emit_bool(bool value);
void emit_nil(void);
void emit_string(const char *str);


/**
 * @brief Generates new ID for label
 * @return new ID
*/
int codegen_next_label_id(void);

/**
 * @brief Generates instruction LABEL with given ID
 * @param label_id unique ID of label
 */
void emit_label(int label_id);

/**
 *@brief Generates an unconditional jump instruction
 *@param label_id    
*/
void emit_jump(int label_id);

/**
 * @brief Generates a conditional jump if two operands are equal
 * @param label_id 
 * @param op1 first operand
 * @param op2 second operand
 */
 void emit_jump_if_eq(int label_id, const char *op1, const char *op2);

/**
 * @brief Generates the mandatory IFJcode26 program prologue
 */
void emit_prologue(void);

void emit_epilogue(void); //TODO dohodnut sa ci treba vobec niaky epilog na konci alebo mozme tuto funkciu odstranit

/**
 * @brief Generates code for the built-in print function
 * @param term The operand to be printed
 */
void emit_builtin_print(const char *term);

/**
 * @brief Generates code for the built-in length funciton of a string
 * @param dst  Destination variable where the length will be stored
 * @param src The source string 
*/
void emit_builtin_length(const char *dst, const char *src);

/**
 * @brief Generates code for the built-in read functions (readi, reads, readf)
 * @param dst Destination variable where the read value will be stored
 * @param type The expected data type to read from input
 */
void emit_builtin_read(const char *dst, const char *type);

/**
 * @brief Generates code for the built-in substring function
 * @param dst Destinantion variable to store the substring
 * @param src Source string
 * @param start Starting index
 * @param end Ending index
 */
void emit_builtin_substring(const char *dst, const char *src, const char *start, const char *end);

/** 
 *@brief  Generates code for the built-in ord function (character to ASCII code)
 *@param dst Destination variable to store the value of the character
 *@param src Source string
 *@param idx Index of the character 
*/
void emit_builtin_ord(const char *dst, const char *src, const char *idx);

/**
 * @brief Generates code for the built-in chr function (ASCII code to character)
 * @param dst Destination variable
 * @param char_code Integer representing ASCII code
 */
void emit_builtin_chr(const char *dst, const char *char_code);

/**
 * @brief Generates code for the built-in function int2float
 * @param dst Destination variable for the float
 * @param src Source integer 
 */
void emit_builtin_int2float(const char *dst, const char *src);

/**
 * @brief Generates code for float to integer
 * @param dst Destination variable for the integer
 * @param src Source float 
 */
void emit_builtin_float2int(const char *dst, const char *src);

/**
 * @brief Generates code for integer to string 
 * @param dst Destination variable for the string
 * @param src Source integer
 */
void emit_builtin_int2string(const char *dst, const char *src);


/**
 * @brief Generates code for addition
 * @param dst Destination variable
 * @param op1 First operand
 * @param op2 Second operand
 */
void emit_add(const char *dst, const char *op1, const char *op2);

/**
 * @brief Generates code for subtraction
 * @param dst Destination variable
 * @param op1 First operand
 * @param op2 Second operand
 */
void emit_sub(const char *dst, const char *op1, const char *op2);

/**
 * @brief Generates code for multiplication
 * @param dst Destination variable
 * @param op1 First operand
 * @param op2 Second operand
 */
void emit_mul(const char *dst, const char *op1, const char *op2);

/**
 * @brief Generates code for division
 * @param dst Destination variable
 * @param op1 First operand
 * @param op2 Second operand
 */
void emit_div(const char *dst, const char *op1, const char *op2);

/**
 *@brief Generates code for 'less than' comparison
 *@param dst Destination variable
 *@param op1 First operand
 *@param op2 Second operand
*/
void emit_lt(const char *dst, const char *op1, const char *op2);

/**
 * @brief Generates code for 'greater than' comparison
 * @param dst Destination variable 
 * @param op1 First operand
 * @param op2 Second operand
 */
void emit_gt(const char *dst, const char *op1, const char *op2);

/**
 * @brief Generates code for equality comparison
 * @param dst Destination boolean variable for the result
 * @param op1 First operand
 * @param op2 Second operand
 */
void emit_eq(const char *dst, const char *op1, const char *op2);

/**
 * @brief Generates code to define a new variable
 * @param var Variable identifier with frame prefix 
 */
void emit_defvar(const char *var);

/**
 * @brief Generates code to assign a value to a variable
 * @param dst Destination variable
 * @param src Source variable
 */
void emit_move(const char *dst, const char *src);

/**
 * @brief Generates code to create a temporary frame
 */
void emit_createframe(void);

/**
 * @brief Generates code to push the temporary frame to the frame stack
 */
void emit_pushframe(void);

/**
 * @brief Generates code to pop the local frame back to the temporary frame
 */
void emit_popframe(void);

/**
 * @brief Generates code to call a function
 * @param function_label The target label of the function
 */
void emit_call(const char *function_label);

/**
 * @brief Generates code to return from a function
 */
void emit_return(void);

/**
 * @brief Generates code to clear stack
 */
void emit_clears(void);

void generate_code(Node *node);

#endif 