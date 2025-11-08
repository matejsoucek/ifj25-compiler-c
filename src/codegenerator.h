//
// Created by Matěj on 22.10.2025.
//

#ifndef IFJ25_COMPILER_CODEGENERATOR_H
#define IFJ25_COMPILER_CODEGENERATOR_H
#include "types/list.h"
#include "types/expression-tree.h"
#include "types/statement.h"

extern int g_if_label_counter;
extern int g_while_label_counter;
extern int g_tmp_counter;


typedef enum{
    LOCAL_FRAME,
    TEMPORARY_FRAME,
    GLOBAL_FRAME,
}FRAME_TYPE;

//function for testing
void codegen_reset_counters(void);

void codegen_set_output_list(ListPtr list);
void codegen_emit(const char *fmt, ...);

/**
 * @brief Generates the initial header of the IFJcode25 program.
 *
 * This function prints mandatory beginning of the IFJcode25 output, including
 * global definitions and initial instructions required before entering main.
 *
 * @note This function should be called exactly once at the beginning of code generation.
 */

void codegen_header(void);
/**
 *
 * This function emits all required IFJcode25 instructions that mark the beginning
 * of a function definition, including the creation of local frames and initialization
 * of return variables.
 *
 * Behavior differs for user-defined functions and the main function:
 * - For regular functions:
 *   - Emits label in form `$<name>`.
 *   - Pushes a new local frame (`PUSHFRAME`).
 *   - Defines and initializes `LF@%retval1` with `nil@nil`.
 * - For the main function:
 *   - Emits label `$$main`.
 *   - Creates the first frame (`CREATEFRAME`) and pushes it (`PUSHFRAME`).
 *   - The main function has no return value.
 *
 * @param func_name Name of the function to generate.
 *
 */
void codegen_function_start(const char *func_name);

/**
 * @brief This function emits IFJcode25 instructions that finalize a function definition.
 * It handles frame cleanup and control flow transfer back to the caller or program end.
 *
 * Behavior differs for user-defined functions and the main function:
 * - For regular functions:
 *   - Pops the local frame (`POPFRAME`).
 *   - Returns control to the caller (`RETURN`).
 * - For the main function:
 *   - Pops the final frame (`POPFRAME`).
 *   - Terminates the program (`EXIT int@0`).
 *
 *@param func_name Name of the function being closed.
 */
void codegen_function_end(const char *func_name);

/**
 * @brief Generates IFJcode25 instructions for a function call.
 *
 * This function emits all necessary IFJcode25 instructions to call another
 * user-defined function. It handles the complete calling convention:
 * - Creates a new temporary frame (TF) for the call.
 * - Defines and initializes argument variables (TF@%1, TF@%2, ...).
 * - Executes the CALL instruction.
 * - Optionally moves the return value (TF@%retval1) into a local variable
 *   of the caller (LF@<result_dst_var>).
 *
 *
 * @param func_name Name of the called function
 * @param result_dst_var Name of the local variable (in LF) where the return
 *                       value will be stored. If NULL, the return value is ignored.
 * @param args Array of argument strings to pass to the function.
 *             Each string represents an operand
 * @param arg_count Number of arguments in the args array.
 *
 */
void codegen_function_call(const char *func_name,
                           const char *result_dst_var,
                           const char **args,
                           int arg_count);

/**
 * @brief Declares a new variable in the specified stack frame.
 *
 * @param frame  Target frame where the variable should be defined
 *               (LOCAL_FRAME, GLOBAL_FRAME, TEMPORARY_FRAME).
 * @param name   Identifier of the variable without frame prefix.
 *
 *
 */
void codegen_defvar(FRAME_TYPE frame, char* name);
/**
 * @brief Checks whether the given string represents a numeric literal.
 *
 * The function accepts both integer and floating-point literals in textual form.
 * Optional leading '+' or '-' is allowed. Only digits and at most one decimal point
 * are permitted in the literal.
 *
 * @param s string to be checked.
 * @return 1 if the string is a valid integer or float literal, otherwise 0.
 */
int is_literal_digit(const char *s);
/**
 * @brief Generates MOVE instruction that assigns a value or identifier to a variable.
 *
 * The function accepts literal numbers (int/float), boolean values, nil, string literals
 * (enclosed in double quotes), or identifiers of variables. Frame prefix is added automatically
 * based on @p frame parameter.
 *
 * @param frame  Target frame of the destination variable (LF/GF/TF).
 * @param dst    Name of the destination variable (without frame prefix).
 * @param src    Source literal or identifier (string form). String literals must start with '"'.
 *
 * @note String literals are currently handled without escape-sequence processing.
 */
void codegen_move(FRAME_TYPE frame, const char *dst, const char *src);
/**
 * @brief Generates WRITE instruction to print a literal or variable.
 *
 * This function formats the operand according to IFJ25 printing rules
 * (floats printed using %a format).
 *
 * @param frame Frame in which identifier (if used) is located
 * @param src   Literal or identifier in string form.
 */
void codegen_write(FRAME_TYPE frame, const char *src);
void codegen_read(FRAME_TYPE frame, const char *dst,const char *src);
/**
 * @brief Formats literal or identifier operand(RAW form).
 *
 * This helper prepares operand string in IFJcode25 format without printing it.
 * Used by MOVE and control instructions (not by WRITE).
 *
 * @param frame Frame prefix is applied if @p src is identifier
 * @param src   Literal or identifier string
 * @param out   Output buffer where the formatted operand is stored
 * @return 1 on success, 0 on invalid input
 */
int codegen_format_operand_raw(FRAME_TYPE frame, const char *src, char *out);
/**
 * @brief Formats literal or identifier operand for PRINT context (WRITE).
 *
 * This helper applies printing formatting rules (integers using %d, floats %a).
 *
 * @param frame Frame prefix is applied if @p src is identifier
 * @param src   Literal or identifier string
 * @param out   Output buffer where the formatted operand is stored
 * @return 1 on success, 0 on invalid input
 */
int codegen_format_operand_print(FRAME_TYPE frame, const char *src, char *out);

void codegen_binoperations(const char* op, FRAME_TYPE frame, const char *dst, const char *x, const char *y);

void codegen_add(FRAME_TYPE frame, const char *dst, const char *x, const char *y);
void codegen_sub(FRAME_TYPE frame, const char *dst, const char *x, const char *y);
void codegen_mul(FRAME_TYPE frame, const char *dst, const char *x, const char *y);
void codegen_div(FRAME_TYPE frame, const char *dst, const char *x, const char *y);
void codegen_idiv(FRAME_TYPE frame, const char *dst, const char *x, const char *y);
void codegen_eq(FRAME_TYPE frame, const char *dst, const char *x, const char *y);
void codegen_gt(FRAME_TYPE frame, const char *dst, const char *x, const char *y);
void codegen_lt(FRAME_TYPE frame, const char *dst, const char *x, const char *y);
void codegen_and(FRAME_TYPE frame, const char *dst, const char *x, const char *y);
void codegen_or(FRAME_TYPE frame, const char *dst, const char *x, const char *y);
void codegen_not(FRAME_TYPE frame, const char *dst, const char *x);
void codegen_concat(FRAME_TYPE frame, const char *dst, const char *x, const char *y);
void codegen_strlen(FRAME_TYPE frame, const char *dst, const char *x);
void codegen_getchar(FRAME_TYPE frame, const char *dst, const char *str, const char *index);
void codegen_setchar(FRAME_TYPE frame, const char *dst, const char *index, const char *new_char);


void codegen_while_start(int label_id);
void codegen_while_condition(FRAME_TYPE frame, const char* condition, int label_id);
void codegen_while_end(int label_id);
void codegen_if(FRAME_TYPE frame, const char* condition, int label_id);
void codegen_else(int label_id);
void codegen_if_end(int label_id);



const char* codegen_arithmetic_expression(ExpressionTreePtr expression, FRAME_TYPE frame, char* result_name);

static int codegen_new_tmp_id();

void codegen_statement(StatementPtr statement, FRAME_TYPE frame);

#endif //IFJ25_COMPILER_CODEGENERATOR_H

