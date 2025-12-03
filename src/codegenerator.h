#ifndef IFJ25_COMPILER_CODEGENERATOR_H
#define IFJ25_COMPILER_CODEGENERATOR_H

#include "parser/parser.h"
#include "types/list.h"
#include "types/expression-tree.h"
#include "types/statement.h"


typedef enum{
    LOCAL_FRAME,
    TEMPORARY_FRAME,
    GLOBAL_FRAME,
}FRAME_TYPE;

/**
 * @brief Resets internal code generator counters.
 */
void codegen_reset_counters(void);

void codegen_set_output_list(ListPtr list);
void codegen_emit(const char *fmt, ...);

/**
 * @brief Generates the initial header of the IFJcode25 program.
 *
 * @note This function should be called exactly once at the beginning of code generation.
 */
void codegen_header(void);

/**
 * @brief Generates built-in function for string comparison ($$strcmp).
 */
void codegen_strcmp(void);

/**
 * @brief Generates built-in function for substring ($$substring).
 */
void codegen_substring(void);

/**
 *
 * This function emits all required IFJcode25 instructions that mark the beginning
 * of a function definition, including the creation of local frames and initialization
 * of return variables.
 *
 * Behavior differs for user-defined functions and the main function
 *
 * @param func_name Name of the function to generate.
 *
 */
void codegen_function_start(const char *func_name);

/**
 * @brief This function emits IFJcode25 instructions that finalize a function definition.
 * It handles frame cleanup and control flow transfer back to the caller or program end.
 *
 * Behavior differs for user-defined functions and the main function
 *@param func_name Name of the function being closed.
 */
void codegen_function_end(const char *func_name);

/**
 * @brief Generates IFJcode25 instructions for a function call.
 *
 * This function emits all necessary IFJcode25 instructions to call another
 * user-defined function
 *
 * @param func_name Name of the called function
 * @param result_dst_var Name of the local variable (in LF) where the return
 * value will be stored. If NULL, the return value is ignored.
 * @param args Array of argument strings to pass to the function.
 * Each string represents an operand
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
 * (LOCAL_FRAME, GLOBAL_FRAME, TEMPORARY_FRAME).
 * @param name   Identifier of the variable without frame prefix.
 *
 *
 */
void codegen_defvar(FRAME_TYPE frame, const char* name);

/**
 * @brief Checks whether the given string represents a numeric literal.
 *
 * @param s string to be checked.
 * @return 1 if the string is a valid integer or float literal, otherwise 0.
 */
int is_literal_digit(const char *s);

/**
 * @brief Escapes a string literal for IFJcode25.
 * Converts special characters to \xyz format.
 *
 * @param s Input raw string.
 * @return Newly allocated escaped string (caller must free).
 */
char *codegen_escape_string(const char *s);

/**
 * @brief Generates MOVE instruction that assigns a value or identifier to a variable.
 *
 *
 * @param frame  Target frame of the destination variable (LF/GF/TF).
 * @param dst    Name of the destination variable (without frame prefix).
 * @param src    Source literal or identifier (string form). String literals must start with '"'.
 *
 */
void codegen_move(FRAME_TYPE frame, const char *dst, const char *src);

/**
 * @brief Generates WRITE instruction to print a literal or variable.
 *
 * @param frame Frame in which identifier (if used) is located
 * @param src   Literal or identifier in string form.
 */
void codegen_write(FRAME_TYPE frame, const char *src);

/**
 * @brief Generates READ instruction to read a value from input into a variable.
 *
 * @param frame Frame in which the destination variable is located (LF/GF/TF).
 * @param dst   Name of the destination variable (without frame prefix).
 * @param src   Type of value to read ("int", "float", or "string").
 */
void codegen_read(FRAME_TYPE frame, const char *dst, const char *src);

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

/**
 * @brief Emits IFJcode25 instructions for a generic binary operation.
 *
 * @param op    String representing the IFJcode25 operation (e.g., "ADD", "SUB").
 * @param frame Frame in which the destination and operands are located.
 * @param dst   Destination variable name for the result.
 * @param x     First operand (variable or literal).
 * @param y     Second operand (variable or literal).
 */
void codegen_binoperations(const char* op, FRAME_TYPE frame, const char *dst, const char *x, const char *y);

/**
 * @brief Emits IFJcode25 instructions for a generic unary operation.
 *
 * @param op    String representing the IFJcode25 operation (e.g., "NOT", "INT2FLOAT").
 * @param frame Frame in which the destination and operands are located.
 * @param dst   Destination variable name for the result.
 * @param x     Operand (variable or literal).
 */
void codegen_unoperations(const char *op, FRAME_TYPE frame, const char *dst, const char *x);

/* Arithmetic and Logic Operations */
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

/* Conversion and String Operations */
void codegen_int2float(FRAME_TYPE frame, const char *dst, const char *x);
void codegen_float2int(FRAME_TYPE frame, const char *dst, const char *x);
void codegen_int2char(FRAME_TYPE frame, const char *dst, const char *x);
void codegen_stri2int(FRAME_TYPE frame, const char *dst, const char *x, const char *y);
void codegen_float2str(FRAME_TYPE frame, const char *dst, const char *x);
void codegen_int2str(FRAME_TYPE frame, const char *dst, const char *x);

void codegen_concat(FRAME_TYPE frame, const char *dst, const char *x, const char *y);
void codegen_strlen(FRAME_TYPE frame, const char *dst, const char *x);
void codegen_getchar(FRAME_TYPE frame, const char *dst, const char *str, const char *index);
void codegen_setchar(FRAME_TYPE frame, const char *dst, const char *index, const char *new_char);

/**
 * @brief Emits the label marking the start of a while loop.
 * @param label_id Unique identifier for the loop, used to generate labels.
 */
void codegen_while_start(int label_id);

/**
 * @brief Emits instructions to evaluate the while loop condition and branch accordingly.
 * @param frame The frame type where the condition variable is located.
 * @param condition The name of the variable holding the condition result.
 * @param label_id Unique identifier for the loop, used to generate labels.
 */
void codegen_while_condition(FRAME_TYPE frame, const char* condition, int label_id);

/**
 * @brief Emits instructions to end the while loop and jump back to the condition check.
 * @param label_id Unique identifier for the loop, used to generate labels.
 */
void codegen_while_end(int label_id);

/**
 * @brief Emits instructions to evaluate an if condition and branch to the else block if false.
 * @param frame The frame type where the condition variable is located.
 * @param condition The name of the variable holding the condition result.
 * @param label_id Unique identifier for the if statement, used to generate labels.
 */
void codegen_if(FRAME_TYPE frame, const char* condition, int label_id);

/**
 * @brief Emits the label marking the start of the else block in an if-else construct.
 * @param label_id Unique identifier for the if statement, used to generate labels.
 */
void codegen_else(int label_id);

/**
 * @brief Emits the label marking the end of an if or if-else construct.
 * @param label_id Unique identifier for the if statement, used to generate labels.
 */
void codegen_if_end(int label_id);


/**
 * @brief Generates IFJcode25 instructions for an arithmetic expression.
 *
 * Traverses the given expression tree and emits instructions to compute the result.
 *
 * @param expression Pointer to the root of the expression tree to generate code for.
 * @param frame The frame type (LOCAL_FRAME, TEMPORARY_FRAME, GLOBAL_FRAME) in which to store the result.
 *
 * @return
 * - Returns a pointer to a string containing the name of the variable holding the result.
 * - The returned string is either `result_name` (if provided) or a newly allocated string for a temporary variable.
 *
 */
const char* codegen_arithmetic_expression(ExpressionTreePtr expression, FRAME_TYPE frame);

/**
 * @brief Generates IFJcode25 instructions for a single statement.
 *
 * Emits code for the given statement node, handling assignments, function calls,
 * control flow, and other supported statement types.
 *
 * @param statement Pointer to the statement to generate code for.
 * @param frame The frame type in which to operate (LOCAL_FRAME, TEMPORARY_FRAME, GLOBAL_FRAME).
 *
 */
void codegen_statement(StatementPtr statement, FRAME_TYPE frame);


/**
 * @brief Generates code for all user-defined functions in the parser's AST.
 * @param parser Pointer to the parser containing the AST.
 */
void codegen_functions(ParserPtr parser);

/**
 * @brief Generates IFJcode25 instructions for the entire program.
 *
 * @param parser Pointer to the parser containing the AST and global variables.
 *
 * @note
 * - This function should be called once to generate the complete program output.
 */
void codegen_program(ParserPtr parser);

#endif //IFJ25_COMPILER_CODEGENERATOR_H