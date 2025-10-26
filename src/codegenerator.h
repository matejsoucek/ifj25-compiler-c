//
// Created by Matěj on 22.10.2025.
//

#ifndef IFJ25_COMPILER_CODEGENERATOR_H
#define IFJ25_COMPILER_CODEGENERATOR_H

typedef enum{
    LOCAL_FRAME,
    TEMPORARY_FRAME,
    GLOBAL_FRAME,
}FRAME_TYPE;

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
 * @brief Marks the beginning of the main execution frame.
 *
 * Generates instructions to enter the main program frame (e.g. CREATEFRAME, PUSHFRAME).
 * Must be called before any instructions that operate on local frame.
 */
void codegen_start(void);
/**
 * @brief Finalizes the IFJcode25 output.
 *
 * Prints the cleanup and termination instructions at the end of the program.
 * Typically this includes POPFRAME and EXIT.
 */
void codegen_end(void);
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

#endif //IFJ25_COMPILER_CODEGENERATOR_H

