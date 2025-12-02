//
// Created by matejsoucek on 10/21/25.
//

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "codegenerator.h"
#include <ctype.h>
#include <stdarg.h>
#include "types/list.h"
#include "types/expression-tree.h"
#include "types/statement.h"
#include "error_codes.h"
#include "parser/parser.h"

static int g_if_label_counter = 0;
static int g_while_label_counter = 0;
static int g_tmp_counter = 0;
static int g_function_has_return = 0;
static int g_pass_mode = 0;
static int g_variable_counter = 0;


static void exit_internal_error() {
    fprintf(stderr, "Internal compiler error\n");
    exit(INTERNAL_ERROR);
}


void codegen_reset_counters() {
    // g_if_label_counter = 0;
    // g_while_label_counter = 0;
    g_tmp_counter = g_tmp_counter - g_variable_counter;
    g_variable_counter = 0;
}

static int codegen_new_tmp_id() {
    ++g_variable_counter;
    return ++g_tmp_counter;
}


static ListPtr codegen_output_list = NULL;

void codegen_set_output_list(ListPtr list) {
    codegen_output_list = list;
}

void codegen_emit(const char *fmt, ...) {
    int is_defvar_lf_or_gf = 0;
    if (strncmp(fmt, "DEFVAR", 6) == 0) {
        if (strstr(fmt, "LF@") != NULL || strstr(fmt, "GF@") != NULL) {
            is_defvar_lf_or_gf = 1;
        }
    }

    if (g_pass_mode == 1) {
        if (!is_defvar_lf_or_gf) {
            return;
        }
    } else if (g_pass_mode == 2) {
        if (is_defvar_lf_or_gf) {
            return;
        }
    }


    va_list args;
    va_start(args, fmt);
    // First, determine required size
    int needed = vsnprintf(NULL, 0, fmt, args);
    va_end(args);
    if (needed < 0) {
        exit_internal_error();
    }
    char *buffer = (char *) malloc(needed + 1);
    if (!buffer) {
        exit_internal_error();
    }
    va_start(args, fmt);
    vsnprintf(buffer, needed + 1, fmt, args);
    va_end(args);
    if (codegen_output_list != NULL) {
        char *copy = strdup(buffer);
        if (!copy) {
            free(buffer);
            exit_internal_error();
        }
        list_append(codegen_output_list, copy);
    } else {
        fputs(buffer, stdout);
    }
    free(buffer);
}

void codegen_strcmp() {
    codegen_emit("# --- Built-in function: $$strcmp(s1, s2) ---\n");
    codegen_emit("LABEL $$strcmp\n");
    codegen_emit("PUSHFRAME\n");
    codegen_emit("DEFVAR LF@%retval1\n");

    codegen_emit("DEFVAR LF@check\n");

    codegen_emit("EQ LF@check LF@%1 LF@%2\n");
    codegen_emit("JUMPIFEQ $$strcmp_eq LF@check bool@true\n");


    codegen_emit("LT LF@check LF@%1 LF@%2\n");
    codegen_emit("JUMPIFEQ $$strcmp_lt LF@check bool@true\n");

    codegen_emit("MOVE LF@%retval1 int@1\n");
    codegen_emit("JUMP $$strcmp_end\n");

    codegen_emit("LABEL $$strcmp_eq\n");
    codegen_emit("MOVE LF@%retval1 int@0\n");
    codegen_emit("JUMP $$strcmp_end\n");

    codegen_emit("LABEL $$strcmp_lt\n");
    codegen_emit("MOVE LF@%retval1 int@-1\n");

    codegen_emit("LABEL $$strcmp_end\n");
    codegen_emit("POPFRAME\n");
    codegen_emit("RETURN\n\n");
}

void codegen_substring() {
    codegen_emit("# --- Built-in function: $$substring(s, i, j) ---\n");
    codegen_emit("LABEL $$substring\n");
    codegen_emit("PUSHFRAME\n");
    codegen_emit("DEFVAR LF@%%retval1\n");
    codegen_emit("MOVE LF@%%retval1 nil@nil\n");

    // i parameter
    codegen_emit("DEFVAR LF@type_i\n");
    codegen_emit("DEFVAR LF@is_i_float\n");
    codegen_emit("DEFVAR LF@i_int\n");
    codegen_emit("DEFVAR LF@is_i_integer_check\n");

    codegen_emit("TYPE LF@type_i LF@%%2\n");
    codegen_emit("EQ LF@is_i_float LF@type_i string@float\n");

    codegen_emit("JUMPIFEQ $sub_i_is_float_1 LF@is_i_float bool@true\n");

    // i is int
    codegen_emit("MOVE LF@i_int LF@%%2\n");
    codegen_emit("JUMP $sub_i_done_1\n");

    // i is float
    codegen_emit("LABEL $sub_i_is_float_1\n");

    // is it whole number?
    codegen_emit("ISINT LF@is_i_integer_check LF@%%2\n");
    codegen_emit("JUMPIFEQ $sub_i_ok_1 LF@is_i_integer_check bool@true\n");
    // not a whole number
    codegen_emit("EXIT int@%d\n", RUNTIME_SEMANTIC_TYPE_ERROR);

    codegen_emit("LABEL $sub_i_ok_1\n");
    codegen_emit("FLOAT2INT LF@i_int LF@%%2\n");

    codegen_emit("LABEL $sub_i_done_1\n");


    // j parameter
    codegen_emit("DEFVAR LF@type_j\n");
    codegen_emit("DEFVAR LF@is_j_float\n");
    codegen_emit("DEFVAR LF@j_int\n");
    codegen_emit("DEFVAR LF@is_j_integer_check\n");

    codegen_emit("TYPE LF@type_j LF@%%3\n");
    codegen_emit("EQ LF@is_j_float LF@type_j string@float\n");
    codegen_emit("JUMPIFEQ $sub_j_is_float_1 LF@is_j_float bool@true\n");

    // j is int
    codegen_emit("MOVE LF@j_int LF@%%3\n");
    codegen_emit("JUMP $sub_j_done_1\n");

    // j is float
    codegen_emit("LABEL $sub_j_is_float_1\n");

    // isint check
    codegen_emit("ISINT LF@is_j_integer_check LF@%%3\n");
    codegen_emit("JUMPIFEQ $sub_j_ok_1 LF@is_j_integer_check bool@true\n");
    codegen_emit("EXIT int@%d\n", RUNTIME_SEMANTIC_TYPE_ERROR);

    codegen_emit("LABEL $sub_j_ok_1\n");
    codegen_emit("FLOAT2INT LF@j_int LF@%%3\n");

    codegen_emit("LABEL $sub_j_done_1\n");

    codegen_emit("DEFVAR LF@len\n");
    codegen_emit("STRLEN LF@len LF@%%1\n");
    codegen_emit("DEFVAR LF@check\n");

    //i < 0 ?
    codegen_emit("LT LF@check LF@i_int int@0\n");
    codegen_emit("JUMPIFEQ $$substring_return LF@check bool@true\n");

    //j < 0 ?
    codegen_emit("LT LF@check LF@j_int int@0\n");
    codegen_emit("JUMPIFEQ $$substring_return LF@check bool@true\n");

    //i > j ?
    codegen_emit("GT LF@check LF@i_int LF@j_int\n");
    codegen_emit("JUMPIFEQ $$substring_return LF@check bool@true\n");

    //i > length(s) ?
    codegen_emit("GT LF@check LF@i_int LF@len\n");
    codegen_emit("JUMPIFEQ $$substring_return LF@check bool@true\n");

    //j > length(s) ?
    codegen_emit("GT LF@check LF@j_int LF@len\n");
    codegen_emit("JUMPIFEQ $$substring_return LF@check bool@true\n");

    //OK
    codegen_emit("DEFVAR LF@result\n");
    codegen_emit("MOVE LF@result string@\n");
    codegen_emit("DEFVAR LF@char\n");

    //while(i < j)
    codegen_emit("LABEL $$substring_loop_start\n");
    codegen_emit("LT LF@check LF@i_int LF@j_int\n");
    codegen_emit("JUMPIFEQ $$substring_loop_end LF@check bool@false\n");

    codegen_emit("GETCHAR LF@char LF@%%1 LF@i_int\n");
    codegen_emit("CONCAT LF@result LF@result LF@char\n");
    codegen_emit("ADD LF@i_int LF@i_int int@1\n");
    codegen_emit("JUMP $$substring_loop_start\n");


    codegen_emit("LABEL $$substring_loop_end\n");
    codegen_emit("MOVE LF@%%retval1 LF@result\n");

    codegen_emit("LABEL $$substring_return\n");
    codegen_emit("POPFRAME\n");
    codegen_emit("RETURN\n\n");
}


void codegen_header() {
    codegen_emit(".IFJcode25\n");
    codegen_emit("# ===== Program start =====\n");
    codegen_emit("JUMP $$main\n\n");
}


void codegen_function_start(const char *func_name) {
    g_function_has_return = 0;

    if (strcmp(func_name, "main") == 0) {
        codegen_emit("LABEL $$%s\n", func_name);
        codegen_emit("CREATEFRAME\n"); // main -> no frame
        codegen_emit("PUSHFRAME\n");
        // main has no return value
    } else {
        // common user functions
        codegen_emit("LABEL $%s\n", func_name);
        codegen_emit("PUSHFRAME\n");
        codegen_emit("DEFVAR LF@%%retval1\n");
        codegen_emit("MOVE LF@%%retval1 nil@nil\n");
    }
}

void codegen_function_end(const char *func_name) {
    if (strcmp(func_name, "main") == 0) {
        // main ends with EXIT
        codegen_emit("POPFRAME\n");
        codegen_emit("EXIT int@0\n");
    } else {
        if (!g_function_has_return) {
            codegen_emit("POPFRAME\n");
            codegen_emit("RETURN\n\n");
        }
    }
}

void codegen_function_call(const char *func_name, const char *result_dst_var, const char **args, int arg_count) {
    // create a new TF for passing parameters
    codegen_emit("CREATEFRAME\n");

    for (int i = 0; i < arg_count; i++) {
        // Define a new variable TF@%<i+1> for each argument
        codegen_emit("DEFVAR TF@%%%d\n", i + 1);

        char formatted[256]; //Helper variable to store formatted argument
        // Arguments from calling function are usually LF
        //Arguments are formatted by our helper function codegen_format_operand_raw()
        codegen_format_operand_raw(LOCAL_FRAME, args[i], formatted);

        // Assign the formatted value into the corresponding TF variable
        codegen_emit("MOVE TF@%%%d %s\n", i + 1, formatted);
    }

    if (func_name[0] == '$') {
        codegen_emit("CALL %s\n", func_name);
    } else {
        codegen_emit("CALL $%s\n", func_name);
    }

    if (result_dst_var != NULL) {
        // If the caller expects a return value, move it from TF@%retval1
        // into the destination variable inside the callers local frame.
        codegen_emit("MOVE LF@%s TF@%%retval1\n", result_dst_var);
    }
}


void codegen_defvar(FRAME_TYPE frame, const char *name) {
    switch (frame) {
        case LOCAL_FRAME:
            codegen_emit("DEFVAR LF@%s\n", name);
            break;
        case TEMPORARY_FRAME:
            codegen_emit("DEFVAR TF@%s\n", name);
            break;
        case GLOBAL_FRAME:
            codegen_emit("DEFVAR GF@%s\n", name);
            break;
    }
}

int is_literal_digit(const char *s) {
    int dot_cnt = 0; //variable used for counting '.' (no more dots than one in number)
    if (*s == '+' || *s == '-') s++; //in case number is negative

    if (!isdigit(*s)) return 0; //first character must be number (except '-' above)

    while (*s) {
        //looping through every character
        if (isdigit(*s)) {
            //if character is digit, move to next
            s++;
            continue;
        }
        if (*s == '.' && dot_cnt == 0) {
            //if the character is dot, make sure it is the only one dot in *s
            dot_cnt = 1;
            s++;
            continue;
        }
        return 0; //everything else is invalid
    }
    return 1;
}

static const char *frame_prefix(FRAME_TYPE f) {
    switch (f) {
        case LOCAL_FRAME: return "LF@";
        case TEMPORARY_FRAME: return "TF@";
        case GLOBAL_FRAME: return "GF@";
    }
    return ""; // it should never happen
}

char *codegen_escape_string(const char *s) {
    size_t input_len = strlen(s);
    size_t output_max_len = input_len * 4 + 1;
    char *output_string = (char *) malloc(output_max_len);

    if (output_string == NULL) {
        exit_internal_error();
    }

    size_t j = 0;

    for (size_t i = 0; i < input_len; i++) {
        unsigned char current_char = (unsigned char) s[i];

        if (current_char <= 32 || current_char == 35 || current_char == 92) {
            int chars_written = sprintf(output_string + j, "\\%03u", current_char);
            j += chars_written;
        } else {
            output_string[j] = current_char;
            j++;
        }
    }

    output_string[j] = '\0';

    return output_string;
}

int codegen_format_operand_raw(FRAME_TYPE frame, const char *src, char *out) {
    if (is_literal_digit(src)) {
        //if the source is digit
        if (strchr(src, '.') != NULL) {
            //check if it includes dot (than it is float)
            sprintf(out, "float@%s", src);
        } else {
            sprintf(out, "int@%s", src);
        }
        return 1;
    } else if (strcmp(src, "true") == 0 || strcmp(src, "false") == 0) {
        //if the source is true or false, then it is boolean
        sprintf(out, "bool@%s", src);
        return 1;
    } else if (strcmp(src, "nil") == 0) {
        //if the source is nil
        sprintf(out, "nil@nil");
        return 1;
    }

    if (strncmp(src, "string@", 7) == 0 ||
        strncmp(src, "int@", 4) == 0 ||
        strncmp(src, "float@", 6) == 0 ||
        strncmp(src, "bool@", 5) == 0 ||
        strncmp(src, "nil@", 4) == 0) {
        strcpy(out, src);
        return 1;
        }

    if (strncmp(src, "LF@", 3) == 0 || strncmp(src, "GF@", 3) == 0 || strncmp(src, "TF@", 3) == 0) {
        strcpy(out, src);
        return 1;
    }

    if (strstr(src, "__") - src == 0 || strstr(src, "!") - src == 0) {
        sprintf(out, "GF@%s", src);
        return 1;
    }
    sprintf(out, "%s%s", frame_prefix(frame), src);
    return 1;
}

int codegen_format_operand_print(FRAME_TYPE frame, const char *src, char *out) {
    if (is_literal_digit(src)) {
        //if the source is digit
        if (strchr(src, '.') != NULL) {
            //check if it includes dot (than it is float)
            double d = strtod(src, NULL);
            sprintf(out, "float@%a", d);
        } else {
            int i = atoi(src);
            sprintf(out, "int@%d", i);
        }
        return 1;
    } else if (strcmp(src, "true") == 0 || strcmp(src, "false") == 0) {
        //if the source is true or false, then it is boolean
        sprintf(out, "bool@%s", src);
        return 1;
    } else if (strcmp(src, "nil") == 0) {
        //if the source is nil
        sprintf(out, "nil@nil");
        return 1;
    }

    if (strncmp(src, "LF@", 3) == 0 || strncmp(src, "GF@", 3) == 0 || strncmp(src, "TF@", 3) == 0) {
        strcpy(out, src);
        return 1;
    }

    sprintf(out, "%s%s", frame_prefix(frame), src);
    return 1;
}

void codegen_move(FRAME_TYPE frame, const char *dst, const char *src) {
    char op[256];
    char op1[256];

    if (strncmp(src, "LF@", 3) == 0 || strncmp(src, "GF@", 3) == 0 || strncmp(src, "TF@", 3) == 0)
        strcpy(op, src);
    else if (!codegen_format_operand_raw(frame, src, op)) {
        exit_internal_error();
    }

    if (strncmp(dst, "LF@", 3) == 0 || strncmp(dst, "GF@", 3) == 0 || strncmp(dst, "TF@", 3) == 0)
        strcpy(op1, dst);
    else if (!codegen_format_operand_raw(frame, dst, op1)) {
        exit_internal_error();
    }

    codegen_emit("MOVE %s %s\n", op1, op);
}

void codegen_write(FRAME_TYPE frame, const char *src) {
    int id = codegen_new_tmp_id();

    char op[256];
    if (!codegen_format_operand_print(frame, src, op)) {
        exit_internal_error();
    }

    char type_var[32];
    sprintf(type_var, "&type_write%d", id);
    codegen_defvar(frame, type_var);
    codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_var, op);

    // is it float?
    char is_float[32];
    sprintf(is_float, "&is_float_write%d", id);
    codegen_defvar(frame, is_float);
    codegen_emit("EQ %s%s %s%s string@float\n", frame_prefix(frame), is_float, frame_prefix(frame), type_var);

    codegen_emit("JUMPIFEQ $write_check_int_%d %s%s bool@true\n", id, frame_prefix(frame), is_float);

    // not a float -> print normally
    codegen_emit("WRITE %s\n", op);
    codegen_emit("JUMP $write_end_%d\n", id);

    // float -> check if it is .00
    codegen_emit("LABEL $write_check_int_%d\n", id);

    char is_integer[32];
    sprintf(is_integer, "&is_integer_write%d", id);
    codegen_defvar(frame, is_integer);
    codegen_emit("ISINT %s%s %s\n", frame_prefix(frame), is_integer, op);

    codegen_emit("JUMPIFEQ $write_as_int_%d %s%s bool@true\n", id, frame_prefix(frame), is_integer);

    // float with no .00
    codegen_emit("WRITE %s\n", op);
    codegen_emit("JUMP $write_end_%d\n", id);

    // it is float with .00 convert to int
    codegen_emit("LABEL $write_as_int_%d\n", id);

    char tmp_int[32];
    sprintf(tmp_int, "&tmp_write_int%d", id);
    codegen_defvar(frame, tmp_int);

    codegen_emit("FLOAT2INT %s%s %s\n", frame_prefix(frame), tmp_int, op);
    codegen_emit("WRITE %s%s\n", frame_prefix(frame), tmp_int);

    codegen_emit("LABEL $write_end_%d\n", id);
}

void codegen_read(FRAME_TYPE frame, const char *dst, const char *var_type) {
    if (strcmp(var_type, "int") != 0 &&
        strcmp(var_type, "float") != 0 &&
        strcmp(var_type, "string") != 0 &&
        strcmp(var_type, "bool") != 0) {
        //invalid var_type
        exit_internal_error();
    }
    codegen_emit("READ %s%s %s\n", frame_prefix(frame), dst, var_type);
}

void codegen_binoperations(const char *op, FRAME_TYPE frame, const char *dst, const char *x, const char *y) {
    char operand1[256];
    char operand2[256];
    if (strncmp(x, "LF@", 3) == 0 || strncmp(x, "GF@", 3) == 0 || strncmp(x, "TF@", 3) == 0)
        strcpy(operand1, x);
    else if (!codegen_format_operand_raw(frame, x, operand1)) {
        exit_internal_error();
    }

    if (strncmp(y, "LF@", 3) == 0 || strncmp(y, "GF@", 3) == 0 || strncmp(y, "TF@", 3) == 0)
        strcpy(operand2, y);
    else if (!codegen_format_operand_raw(frame, y, operand2)) {
        exit_internal_error();
    }

    codegen_emit("%s %s%s %s %s\n", op, frame_prefix(frame), dst, operand1, operand2);
}

void codegen_unoperations(const char *op, FRAME_TYPE frame, const char *dst, const char *x) {
    char operand1[256];
    if (!codegen_format_operand_raw(frame, x, operand1)) {
        exit_internal_error();
    }
    codegen_emit("%s %s%s %s\n", op, frame_prefix(frame), dst, operand1);
}

void codegen_add(FRAME_TYPE frame, const char *dst, const char *x, const char *y) {
    int id = codegen_new_tmp_id();

    char op_x[256], op_y[256];
    codegen_format_operand_raw(frame, x, op_x);
    codegen_format_operand_raw(frame, y, op_y);

    char type_x[32], type_y[32];
    sprintf(type_x, "&type_x%d", id);
    sprintf(type_y, "&type_y%d", id);
    codegen_defvar(frame, type_x);
    codegen_defvar(frame, type_y);

    codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_x, op_x);
    codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_y, op_y);


    char is_x_str[32], is_y_str[32], bothStr[32];
    sprintf(is_x_str, "&is_x_str%d", id);
    sprintf(is_y_str, "&is_y_str%d", id);
    sprintf(bothStr, "&bothStr%d", id);
    codegen_defvar(frame, is_x_str);
    codegen_defvar(frame, is_y_str);
    codegen_defvar(frame, bothStr);

    codegen_emit("EQ %s%s %s%s string@string\n", frame_prefix(frame), is_x_str, frame_prefix(frame), type_x);

    codegen_emit("EQ %s%s %s%s string@string\n", frame_prefix(frame), is_y_str, frame_prefix(frame), type_y);

    codegen_and(frame, bothStr, is_x_str, is_y_str);

    codegen_emit("JUMPIFEQ $add_str_%d %s%s bool@true\n", id, frame_prefix(frame), bothStr);

    char is_x_int[32], is_y_int[32], is_x_float[32], is_y_float[32];
    char is_x_num[32], is_y_num[32], both_num[32];

    sprintf(is_x_int, "&is_x_int%d", id);
    sprintf(is_y_int, "&is_y_int%d", id);
    sprintf(is_x_float, "&is_x_float%d", id);
    sprintf(is_y_float, "&is_y_float%d", id);
    sprintf(is_x_num, "&is_x_num%d", id);
    sprintf(is_y_num, "&is_y_num%d", id);
    sprintf(both_num, "&both_num%d", id);

    codegen_defvar(frame, is_x_int);
    codegen_defvar(frame, is_y_int);
    codegen_defvar(frame, is_x_float);
    codegen_defvar(frame, is_y_float);
    codegen_defvar(frame, is_x_num);
    codegen_defvar(frame, is_y_num);
    codegen_defvar(frame, both_num);

    codegen_emit("EQ %s%s %s%s string@int\n", frame_prefix(frame), is_x_int, frame_prefix(frame), type_x);

    codegen_emit("EQ %s%s %s%s string@float\n", frame_prefix(frame), is_x_float, frame_prefix(frame), type_x);

    codegen_or(frame, is_x_num, is_x_int, is_x_float);

    codegen_emit("EQ %s%s %s%s string@int\n", frame_prefix(frame), is_y_int, frame_prefix(frame), type_y);

    codegen_emit("EQ %s%s %s%s string@float\n", frame_prefix(frame), is_y_float, frame_prefix(frame), type_y);

    codegen_or(frame, is_y_num, is_y_int, is_y_float);

    codegen_and(frame, both_num, is_x_num, is_y_num);

    codegen_emit("JUMPIFEQ $add_num_%d %s%s bool@true\n", id, frame_prefix(frame), both_num);

    codegen_emit("EXIT int@%d\n", RUNTIME_SEMANTIC_TYPE_ERROR);

    codegen_emit("LABEL $add_str_%d\n", id);
    codegen_concat(frame, dst, op_x, op_y);
    codegen_emit("JUMP $add_end_%d\n", id);


    codegen_emit("LABEL $add_num_%d\n", id);

    char x_conv[32], y_conv[32], x_conv_full[128], y_conv_full[128];
    sprintf(x_conv, "&conv_x%d", id);
    sprintf(y_conv, "&conv_y%d", id);
    codegen_defvar(frame, x_conv);
    codegen_defvar(frame, y_conv);

    sprintf(x_conv_full, "%s%s", frame_prefix(frame), x_conv);
    sprintf(y_conv_full, "%s%s", frame_prefix(frame), y_conv);


    char any_float[32];
    sprintf(any_float, "&any_float%d", id);
    codegen_defvar(frame, any_float);

    codegen_or(frame, any_float, is_x_float, is_y_float);


    codegen_emit("JUMPIFEQ $add_intint_%d %s%s bool@false\n", id, frame_prefix(frame), any_float);

    codegen_emit("JUMPIFEQ $x_is_float_%d %s%s bool@true\n", id, frame_prefix(frame), is_x_float);
    codegen_emit("INT2FLOAT %s %s\n", x_conv_full, op_x);
    codegen_emit("JUMP $x_done_%d\n", id);
    codegen_emit("LABEL $x_is_float_%d\n", id);
    codegen_emit("MOVE %s %s\n", x_conv_full, op_x);
    codegen_emit("LABEL $x_done_%d\n", id);

    codegen_emit("JUMPIFEQ $y_is_float_%d %s%s bool@true\n", id, frame_prefix(frame), is_y_float);
    codegen_emit("INT2FLOAT %s %s\n", y_conv_full, op_y);
    codegen_emit("JUMP $add_float_%d\n", id);
    codegen_emit("LABEL $y_is_float_%d\n", id);
    codegen_emit("MOVE %s %s\n", y_conv_full, op_y);

    codegen_emit("LABEL $add_float_%d\n", id);
    codegen_binoperations("ADD", frame, dst, x_conv_full, y_conv_full);
    codegen_emit("JUMP $add_end_%d\n", id);

    codegen_emit("LABEL $add_intint_%d\n", id);

    codegen_emit("INT2FLOAT %s %s\n", x_conv_full, op_x);
    codegen_emit("INT2FLOAT %s %s\n", y_conv_full, op_y);

    codegen_binoperations("ADD", frame, dst, x_conv_full, y_conv_full);

    codegen_emit("LABEL $add_end_%d\n", id);
}

void codegen_sub(FRAME_TYPE frame, const char *dst, const char *x, const char *y) {
    int id = codegen_new_tmp_id();

    char op_x[256], op_y[256];
    codegen_format_operand_raw(frame, x, op_x);
    codegen_format_operand_raw(frame, y, op_y);


    char type_x[32], type_y[32];
    sprintf(type_x, "&type_x%d", id);
    sprintf(type_y, "&type_y%d", id);
    codegen_defvar(frame, type_x);
    codegen_defvar(frame, type_y);

    codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_x, op_x);
    codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_y, op_y);


    char is_x_int[32], is_y_int[32], is_x_float[32], is_y_float[32];
    char is_x_num[32], is_y_num[32], both_num[32];

    sprintf(is_x_int, "&is_x_int%d", id);
    sprintf(is_y_int, "&is_y_int%d", id);
    sprintf(is_x_float, "&is_x_float%d", id);
    sprintf(is_y_float, "&is_y_float%d", id);
    sprintf(is_x_num, "&is_x_num%d", id);
    sprintf(is_y_num, "&is_y_num%d", id);
    sprintf(both_num, "&both_num%d", id);

    codegen_defvar(frame, is_x_int);
    codegen_defvar(frame, is_y_int);
    codegen_defvar(frame, is_x_float);
    codegen_defvar(frame, is_y_float);
    codegen_defvar(frame, is_x_num);
    codegen_defvar(frame, is_y_num);
    codegen_defvar(frame, both_num);


    codegen_emit("EQ %s%s %s%s string@int\n", frame_prefix(frame), is_x_int, frame_prefix(frame), type_x);

    codegen_emit("EQ %s%s %s%s string@float\n", frame_prefix(frame), is_x_float, frame_prefix(frame), type_x);

    codegen_or(frame, is_x_num, is_x_int, is_x_float);


    codegen_emit("EQ %s%s %s%s string@int\n", frame_prefix(frame), is_y_int, frame_prefix(frame), type_y);

    codegen_emit("EQ %s%s %s%s string@float\n", frame_prefix(frame), is_y_float, frame_prefix(frame), type_y);

    codegen_or(frame, is_y_num, is_y_int, is_y_float);

    codegen_and(frame, both_num, is_x_num, is_y_num);

    codegen_emit("JUMPIFEQ $sub_num_%d %s%s bool@true\n", id, frame_prefix(frame), both_num);

    codegen_emit("EXIT int@%d\n", RUNTIME_SEMANTIC_TYPE_ERROR);

    codegen_emit("LABEL $sub_num_%d\n", id);

    char x_conv[32], y_conv[32], x_conv_full[128], y_conv_full[128];
    sprintf(x_conv, "&conv_x%d", id);
    sprintf(y_conv, "&conv_y%d", id);
    codegen_defvar(frame, x_conv);
    codegen_defvar(frame, y_conv);

    sprintf(x_conv_full, "%s%s", frame_prefix(frame), x_conv);
    sprintf(y_conv_full, "%s%s", frame_prefix(frame), y_conv);


    char any_float[32];
    sprintf(any_float, "&any_float%d", id);
    codegen_defvar(frame, any_float);

    codegen_or(frame, any_float, is_x_float, is_y_float);

    codegen_emit("JUMPIFEQ $sub_intint_%d %s%s bool@false\n", id, frame_prefix(frame), any_float);

    codegen_emit("JUMPIFEQ $x_is_float_%d %s%s bool@true\n", id, frame_prefix(frame), is_x_float);
    codegen_emit("INT2FLOAT %s %s\n", x_conv_full, op_x);
    codegen_emit("JUMP $x_done_%d\n", id);
    codegen_emit("LABEL $x_is_float_%d\n", id);
    codegen_emit("MOVE %s %s\n", x_conv_full, op_x);
    codegen_emit("LABEL $x_done_%d\n", id);

    codegen_emit("JUMPIFEQ $y_is_float_%d %s%s bool@true\n", id, frame_prefix(frame), is_y_float);
    codegen_emit("INT2FLOAT %s %s\n", y_conv_full, op_y);
    codegen_emit("JUMP $sub_float_%d\n", id);
    codegen_emit("LABEL $y_is_float_%d\n", id);
    codegen_emit("MOVE %s %s\n", y_conv_full, op_y);

    codegen_emit("LABEL $sub_float_%d\n", id);
    codegen_binoperations("SUB", frame, dst, x_conv_full, y_conv_full);
    codegen_emit("JUMP $sub_end_%d\n", id);

    codegen_emit("LABEL $sub_intint_%d\n", id);

    codegen_emit("INT2FLOAT %s %s\n", x_conv_full, op_x);
    codegen_emit("INT2FLOAT %s %s\n", y_conv_full, op_y);

    codegen_binoperations("SUB", frame, dst, x_conv_full, y_conv_full);

    codegen_emit("LABEL $sub_end_%d\n", id);
}

void codegen_mul(FRAME_TYPE frame, const char *dst, const char *x, const char *y) {
    int id = codegen_new_tmp_id();

    char op_x[256], op_y[256];
    codegen_format_operand_raw(frame, x, op_x);
    codegen_format_operand_raw(frame, y, op_y);

    char type_x[32], type_y[32];
    sprintf(type_x, "&type_x%d", id);
    sprintf(type_y, "&type_y%d", id);
    codegen_defvar(frame, type_x);
    codegen_defvar(frame, type_y);

    codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_x, op_x);
    codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_y, op_y);

    char is_x_int[32], is_y_int[32], is_x_float[32], is_y_float[32];
    char is_x_num[32], is_y_num[32], both_num[32];
    char is_x_str[32], is_str_num[32];

    sprintf(is_x_int, "&is_x_int%d", id);
    sprintf(is_y_int, "&is_y_int%d", id);
    sprintf(is_x_float, "&is_x_float%d", id);
    sprintf(is_y_float, "&is_y_float%d", id);
    sprintf(is_x_num, "&is_x_num%d", id);
    sprintf(is_y_num, "&is_y_num%d", id);
    sprintf(both_num, "&both_num%d", id);
    sprintf(is_x_str, "&is_x_str%d", id);
    sprintf(is_str_num, "&is_str_num%d", id);

    codegen_defvar(frame, is_x_int);
    codegen_defvar(frame, is_y_int);
    codegen_defvar(frame, is_x_float);
    codegen_defvar(frame, is_y_float);
    codegen_defvar(frame, is_x_num);
    codegen_defvar(frame, is_y_num);
    codegen_defvar(frame, both_num);
    codegen_defvar(frame, is_x_str);
    codegen_defvar(frame, is_str_num);

    codegen_emit("EQ %s%s %s%s string@int\n", frame_prefix(frame), is_x_int, frame_prefix(frame), type_x);
    codegen_emit("EQ %s%s %s%s string@float\n", frame_prefix(frame), is_x_float, frame_prefix(frame), type_x);
    codegen_or(frame, is_x_num, is_x_int, is_x_float);

    codegen_emit("EQ %s%s %s%s string@int\n", frame_prefix(frame), is_y_int, frame_prefix(frame), type_y);
    codegen_emit("EQ %s%s %s%s string@float\n", frame_prefix(frame), is_y_float, frame_prefix(frame), type_y);
    codegen_or(frame, is_y_num, is_y_int, is_y_float);

    codegen_and(frame, both_num, is_x_num, is_y_num);
    codegen_emit("JUMPIFEQ $mul_num_%d %s%s bool@true\n", id, frame_prefix(frame), both_num);

    codegen_emit("EQ %s%s %s%s string@string\n", frame_prefix(frame), is_x_str, frame_prefix(frame), type_x);
    codegen_and(frame, is_str_num, is_x_str, is_y_num);
    codegen_emit("JUMPIFEQ $mul_str_num_%d %s%s bool@true\n", id, frame_prefix(frame), is_str_num);

    codegen_emit("EXIT int@%d\n", RUNTIME_SEMANTIC_TYPE_ERROR);

    codegen_emit("LABEL $mul_str_num_%d\n", id);

    char is_y_integer[32];
    sprintf(is_y_integer, "&is_y_integral%d", id);
    codegen_defvar(frame, is_y_integer);
    codegen_emit("ISINT %s%s %s\n", frame_prefix(frame), is_y_integer, op_y);
    codegen_emit("JUMPIFEQ $mul_error_%d %s%s bool@false\n", id, frame_prefix(frame), is_y_integer);

    char is_neg[32];
    sprintf(is_neg, "&is_neg%d", id);
    codegen_defvar(frame, is_neg);
    codegen_emit("LT %s%s %s int@0\n", frame_prefix(frame), is_neg, op_y);
    codegen_emit("JUMPIFEQ $mul_error_%d %s%s bool@true\n", id, frame_prefix(frame), is_neg);

    char y_conv_int_name[32], y_conv_int_full[128];
    sprintf(y_conv_int_name, "&conv_y_int%d", id);
    codegen_defvar(frame, y_conv_int_name);
    sprintf(y_conv_int_full, "%s%s", frame_prefix(frame), y_conv_int_name);


    codegen_emit("JUMPIFEQ $mul_str_num_convert_%d %s%s bool@true\n", id, frame_prefix(frame), is_y_float);

    codegen_emit("MOVE %s %s\n", y_conv_int_full, op_y);
    codegen_emit("JUMP $mul_str_loop_prep_%d\n", id);

    codegen_emit("LABEL $mul_str_num_convert_%d\n", id);
    codegen_emit("FLOAT2INT %s %s\n", y_conv_int_full, op_y);

    codegen_emit("LABEL $mul_str_loop_prep_%d\n", id);

    char counter_name[32], counter_full[128], is_less_name[32], is_less_full[128];
    sprintf(counter_name, "&iter_i%d", id);
    sprintf(is_less_name, "&is_less%d", id);
    codegen_defvar(frame, counter_name);
    codegen_defvar(frame, is_less_name);
    sprintf(counter_full, "%s%s", frame_prefix(frame), counter_name);
    sprintf(is_less_full, "%s%s", frame_prefix(frame), is_less_name);

    codegen_emit("MOVE %s%s int@0\n", frame_prefix(frame), counter_name);
    codegen_emit("MOVE %s%s string@\n", frame_prefix(frame), dst);

    codegen_emit("LABEL $mul_loop_start_%d\n", id);
    codegen_emit("LT %s %s %s\n", is_less_full, counter_full, y_conv_int_full);
    codegen_emit("JUMPIFEQ $mul_loop_end_%d %s bool@false\n", id, is_less_full);

    codegen_concat(frame, dst, dst, op_x);

    codegen_emit("ADD %s %s int@1\n", counter_full, counter_full);
    codegen_emit("JUMP $mul_loop_start_%d\n", id);

    codegen_emit("LABEL $mul_loop_end_%d\n", id);
    codegen_emit("JUMP $mul_end_%d\n", id);

    codegen_emit("LABEL $mul_error_%d\n", id);
    codegen_emit("EXIT int@%d\n", RUNTIME_SEMANTIC_TYPE_ERROR);
    codegen_emit("JUMP $mul_end_%d\n", id);

    codegen_emit("LABEL $mul_num_%d\n", id);

    char x_conv[32], y_conv[32], x_conv_full[128], y_conv_full[128];
    sprintf(x_conv, "&conv_x%d", id);
    sprintf(y_conv, "&conv_y%d", id);
    codegen_defvar(frame, x_conv);
    codegen_defvar(frame, y_conv);

    sprintf(x_conv_full, "%s%s", frame_prefix(frame), x_conv);
    sprintf(y_conv_full, "%s%s", frame_prefix(frame), y_conv);

    char any_float[32];
    sprintf(any_float, "&any_float%d", id);
    codegen_defvar(frame, any_float);

    codegen_or(frame, any_float, is_x_float, is_y_float);

    codegen_emit("JUMPIFEQ $mul_intint_%d %s%s bool@false\n", id, frame_prefix(frame), any_float);

    codegen_emit("JUMPIFEQ $x_is_float_%d %s%s bool@true\n", id, frame_prefix(frame), is_x_float);
    codegen_emit("INT2FLOAT %s %s\n", x_conv_full, op_x);
    codegen_emit("JUMP $x_done_%d\n", id);
    codegen_emit("LABEL $x_is_float_%d\n", id);
    codegen_emit("MOVE %s %s\n", x_conv_full, op_x);
    codegen_emit("LABEL $x_done_%d\n", id);

    codegen_emit("JUMPIFEQ $y_is_float_%d %s%s bool@true\n", id, frame_prefix(frame), is_y_float);
    codegen_emit("INT2FLOAT %s %s\n", y_conv_full, op_y);
    codegen_emit("JUMP $mul_float_%d\n", id);
    codegen_emit("LABEL $y_is_float_%d\n", id);
    codegen_emit("MOVE %s %s\n", y_conv_full, op_y);

    codegen_emit("LABEL $mul_float_%d\n", id);
    codegen_binoperations("MUL", frame, dst, x_conv_full, y_conv_full);
    codegen_emit("JUMP $mul_end_%d\n", id);

    codegen_emit("LABEL $mul_intint_%d\n", id);

    codegen_emit("INT2FLOAT %s %s\n", x_conv_full, op_x);
    codegen_emit("INT2FLOAT %s %s\n", y_conv_full, op_y);

    codegen_binoperations("MUL", frame, dst, x_conv_full, y_conv_full);

    codegen_emit("LABEL $mul_end_%d\n", id);
}

void codegen_div(FRAME_TYPE frame, const char *dst, const char *x, const char *y) {
    int id = codegen_new_tmp_id();

    char op_x[256], op_y[256];
    codegen_format_operand_raw(frame, x, op_x);
    codegen_format_operand_raw(frame, y, op_y);

    char type_x[32], type_y[32];
    sprintf(type_x, "&type_x%d", id);
    sprintf(type_y, "&type_y%d", id);
    codegen_defvar(frame, type_x);
    codegen_defvar(frame, type_y);

    codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_x, op_x);
    codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_y, op_y);

    char is_x_int[32], is_y_int[32], is_x_float[32], is_y_float[32];
    char is_x_num[32], is_y_num[32], both_num[32];

    sprintf(is_x_int, "&is_x_int%d", id);
    sprintf(is_y_int, "&is_y_int%d", id);
    sprintf(is_x_float, "&is_x_float%d", id);
    sprintf(is_y_float, "&is_y_float%d", id);
    sprintf(is_x_num, "&is_x_num%d", id);
    sprintf(is_y_num, "&is_y_num%d", id);
    sprintf(both_num, "&both_num%d", id);

    codegen_defvar(frame, is_x_int);
    codegen_defvar(frame, is_y_int);
    codegen_defvar(frame, is_x_float);
    codegen_defvar(frame, is_y_float);
    codegen_defvar(frame, is_x_num);
    codegen_defvar(frame, is_y_num);
    codegen_defvar(frame, both_num);

    codegen_emit("EQ %s%s %s%s string@int\n", frame_prefix(frame), is_x_int, frame_prefix(frame), type_x);
    codegen_emit("EQ %s%s %s%s string@float\n", frame_prefix(frame), is_x_float, frame_prefix(frame), type_x);
    codegen_or(frame, is_x_num, is_x_int, is_x_float);

    codegen_emit("EQ %s%s %s%s string@int\n", frame_prefix(frame), is_y_int, frame_prefix(frame), type_y);
    codegen_emit("EQ %s%s %s%s string@float\n", frame_prefix(frame), is_y_float, frame_prefix(frame), type_y);
    codegen_or(frame, is_y_num, is_y_int, is_y_float);

    codegen_and(frame, both_num, is_x_num, is_y_num);

    codegen_emit("JUMPIFEQ $div_num_%d %s%s bool@true\n", id, frame_prefix(frame), both_num);

    codegen_emit("EXIT int@%d\n", RUNTIME_SEMANTIC_TYPE_ERROR);

    codegen_emit("LABEL $div_num_%d\n", id);


    char is_zero[32];
    sprintf(is_zero, "&is_zero%d", id);
    codegen_defvar(frame, is_zero);

    // when y is int
    codegen_emit("JUMPIFEQ $div_check_int_%d %s%s bool@true\n", id, frame_prefix(frame), is_y_int);
    // when y is float
    codegen_emit("JUMPIFEQ $div_check_float_%d %s%s bool@true\n", id, frame_prefix(frame), is_y_float);
    // theoretically should never fall here, but if it does:
    codegen_emit("EXIT int@%d\n", RUNTIME_SEMANTIC_TYPE_ERROR);

    // int branch
    codegen_emit("LABEL $div_check_int_%d\n", id);
    codegen_emit("EQ %s%s %s int@0\n", frame_prefix(frame), is_zero, op_y);
    codegen_emit("JUMP $div_check_done_%d\n", id);

    // float branch
    codegen_emit("LABEL $div_check_float_%d\n", id);
    codegen_emit("EQ %s%s %s float@0x0p+0\n", frame_prefix(frame), is_zero, op_y);

    codegen_emit("LABEL $div_check_done_%d\n", id);
    codegen_emit("JUMPIFEQ $div_error_zero_%d %s%s bool@true\n", id, frame_prefix(frame), is_zero);


    char x_conv[32], y_conv[32], x_conv_full[128], y_conv_full[128];
    sprintf(x_conv, "&conv_x%d", id);
    sprintf(y_conv, "&conv_y%d", id);
    codegen_defvar(frame, x_conv);
    codegen_defvar(frame, y_conv);

    sprintf(x_conv_full, "%s%s", frame_prefix(frame), x_conv);
    sprintf(y_conv_full, "%s%s", frame_prefix(frame), y_conv);

    codegen_emit("JUMPIFEQ $x_is_float_%d %s%s bool@true\n", id, frame_prefix(frame), is_x_float);
    codegen_emit("INT2FLOAT %s %s\n", x_conv_full, op_x);
    codegen_emit("JUMP $x_done_%d\n", id);
    codegen_emit("LABEL $x_is_float_%d\n", id);
    codegen_emit("MOVE %s %s\n", x_conv_full, op_x);
    codegen_emit("LABEL $x_done_%d\n", id);

    codegen_emit("JUMPIFEQ $y_is_float_%d %s%s bool@true\n", id, frame_prefix(frame), is_y_float);
    codegen_emit("INT2FLOAT %s %s\n", y_conv_full, op_y);
    codegen_emit("JUMP $div_float_%d\n", id);
    codegen_emit("LABEL $y_is_float_%d\n", id);
    codegen_emit("MOVE %s %s\n", y_conv_full, op_y);

    codegen_emit("LABEL $div_float_%d\n", id);
    codegen_binoperations("DIV", frame, dst, x_conv_full, y_conv_full);
    codegen_emit("JUMP $div_end_%d\n", id);

    codegen_emit("LABEL $div_error_zero_%d\n", id);
    codegen_emit("EXIT int@%d\n", RUNTIME_WRONG_VALUE_OPERAND);

    codegen_emit("LABEL $div_end_%d\n", id);
}

void codegen_idiv(FRAME_TYPE frame, const char *dst, const char *x, const char *y) {
    codegen_binoperations("IDIV", frame, dst, x, y);
}

void codegen_eq(FRAME_TYPE frame, const char *dst, const char *x, const char *y) {
    int id = codegen_new_tmp_id();

    char op_x[256], op_y[256];
    codegen_format_operand_raw(frame, x, op_x);
    codegen_format_operand_raw(frame, y, op_y);

    char type_x[32], type_y[32];
    sprintf(type_x, "&type_x%d", id);
    sprintf(type_y, "&type_y%d", id);
    codegen_defvar(frame, type_x);
    codegen_defvar(frame, type_y);

    codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_x, op_x);
    codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_y, op_y);

    char is_type_eq[32];
    sprintf(is_type_eq, "&is_type_eq%d", id);
    codegen_defvar(frame, is_type_eq);

    codegen_emit("EQ %s%s %s%s %s%s\n", frame_prefix(frame), is_type_eq, frame_prefix(frame), type_x,
                 frame_prefix(frame), type_y);

    codegen_emit("JUMPIFEQ $eq_direct_compare_%d %s%s bool@true\n", id, frame_prefix(frame), is_type_eq);

    char is_x_nil[32], is_y_nil[32], is_any_nil[32];
    sprintf(is_x_nil, "&is_x_nil%d", id);
    sprintf(is_y_nil, "&is_y_nil%d", id);
    sprintf(is_any_nil, "&is_any_nil%d", id);
    codegen_defvar(frame, is_x_nil);
    codegen_defvar(frame, is_y_nil);
    codegen_defvar(frame, is_any_nil);

    codegen_emit("EQ %s%s %s%s string@nil\n", frame_prefix(frame), is_x_nil, frame_prefix(frame), type_x);
    codegen_emit("EQ %s%s %s%s string@nil\n", frame_prefix(frame), is_y_nil, frame_prefix(frame), type_y);
    codegen_or(frame, is_any_nil, is_x_nil, is_y_nil);

    codegen_emit("JUMPIFEQ $eq_direct_compare_%d %s%s bool@true\n", id, frame_prefix(frame), is_any_nil);

    char is_x_int[32], is_y_int[32], is_x_float[32], is_y_float[32];
    char is_x_num[32], is_y_num[32], both_num[32];

    sprintf(is_x_int, "&is_x_int%d", id);
    sprintf(is_y_int, "&is_y_int%d", id);
    sprintf(is_x_float, "&is_x_float%d", id);
    sprintf(is_y_float, "&is_y_float%d", id);
    sprintf(is_x_num, "&is_x_num%d", id);
    sprintf(is_y_num, "&is_y_num%d", id);
    sprintf(both_num, "&both_num%d", id);

    codegen_defvar(frame, is_x_int);
    codegen_defvar(frame, is_y_int);
    codegen_defvar(frame, is_x_float);
    codegen_defvar(frame, is_y_float);
    codegen_defvar(frame, is_x_num);
    codegen_defvar(frame, is_y_num);
    codegen_defvar(frame, both_num);

    // X num?
    codegen_emit("EQ %s%s %s%s string@int\n", frame_prefix(frame), is_x_int, frame_prefix(frame), type_x);
    codegen_emit("EQ %s%s %s%s string@float\n", frame_prefix(frame), is_x_float, frame_prefix(frame), type_x);
    codegen_or(frame, is_x_num, is_x_int, is_x_float);

    // Y num?
    codegen_emit("EQ %s%s %s%s string@int\n", frame_prefix(frame), is_y_int, frame_prefix(frame), type_y);
    codegen_emit("EQ %s%s %s%s string@float\n", frame_prefix(frame), is_y_float, frame_prefix(frame), type_y);
    codegen_or(frame, is_y_num, is_y_int, is_y_float);

    // both num
    codegen_and(frame, both_num, is_x_num, is_y_num);
    codegen_emit("JUMPIFEQ $eq_num_convert_%d %s%s bool@true\n", id, frame_prefix(frame), both_num);

    // not the same type -> false
    codegen_emit("MOVE %s%s bool@false\n", frame_prefix(frame), dst);
    codegen_emit("JUMP $eq_end_%d\n", id);

    // conversion and comparison (int vs float)
    codegen_emit("LABEL $eq_num_convert_%d\n", id);

    char x_conv_full[128], y_conv_full[128];
    char x_tmp_float[32], y_tmp_float[32];
    sprintf(x_tmp_float, "&tmp_f_x%d", id);
    sprintf(y_tmp_float, "&tmp_f_y%d", id);
    codegen_defvar(frame, x_tmp_float);
    codegen_defvar(frame, y_tmp_float);

    sprintf(x_conv_full, "%s%s", frame_prefix(frame), x_tmp_float);
    sprintf(y_conv_full, "%s%s", frame_prefix(frame), y_tmp_float);

    //one of them must be float and the other one int

    //convert x
    codegen_emit("JUMPIFEQ $x_is_float_eq_%d %s%s bool@true\n", id, frame_prefix(frame), is_x_float);
    codegen_emit("INT2FLOAT %s %s\n", x_conv_full, op_x);
    codegen_emit("JUMP $x_done_eq_%d\n", id);
    codegen_emit("LABEL $x_is_float_eq_%d\n", id);
    codegen_emit("MOVE %s %s\n", x_conv_full, op_x);
    codegen_emit("LABEL $x_done_eq_%d\n", id);

    //convert y
    codegen_emit("JUMPIFEQ $y_is_float_eq_%d %s%s bool@true\n", id, frame_prefix(frame), is_y_float);
    codegen_emit("INT2FLOAT %s %s\n", y_conv_full, op_y);
    codegen_emit("JUMP $y_done_eq_%d\n", id);
    codegen_emit("LABEL $y_is_float_eq_%d\n", id);
    codegen_emit("MOVE %s %s\n", y_conv_full, op_y);
    codegen_emit("LABEL $y_done_eq_%d\n", id);

    codegen_binoperations("EQ", frame, dst, x_conv_full, y_conv_full);
    codegen_emit("JUMP $eq_end_%d\n", id);

    codegen_emit("LABEL $eq_direct_compare_%d\n", id);
    codegen_binoperations("EQ", frame, dst, op_x, op_y);

    codegen_emit("LABEL $eq_end_%d\n", id);
}

void codegen_gt(FRAME_TYPE frame, const char *dst, const char *x, const char *y) {
    int id = codegen_new_tmp_id();

    char op_x[256], op_y[256];
    codegen_format_operand_raw(frame, x, op_x);
    codegen_format_operand_raw(frame, y, op_y);

    char type_x[32], type_y[32];
    sprintf(type_x, "&type_x%d", id);
    sprintf(type_y, "&type_y%d", id);
    codegen_defvar(frame, type_x);
    codegen_defvar(frame, type_y);

    codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_x, op_x);
    codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_y, op_y);

    char is_x_int[32], is_y_int[32], is_x_float[32], is_y_float[32];
    char is_x_num[32], is_y_num[32], both_num[32];

    sprintf(is_x_int, "&is_x_int%d", id);
    sprintf(is_y_int, "&is_y_int%d", id);
    sprintf(is_x_float, "&is_x_float%d", id);
    sprintf(is_y_float, "&is_y_float%d", id);
    sprintf(is_x_num, "&is_x_num%d", id);
    sprintf(is_y_num, "&is_y_num%d", id);
    sprintf(both_num, "&both_num%d", id);

    codegen_defvar(frame, is_x_int);
    codegen_defvar(frame, is_y_int);
    codegen_defvar(frame, is_x_float);
    codegen_defvar(frame, is_y_float);
    codegen_defvar(frame, is_x_num);
    codegen_defvar(frame, is_y_num);
    codegen_defvar(frame, both_num);

    codegen_emit("EQ %s%s %s%s string@int\n", frame_prefix(frame), is_x_int, frame_prefix(frame), type_x);
    codegen_emit("EQ %s%s %s%s string@float\n", frame_prefix(frame), is_x_float, frame_prefix(frame), type_x);
    codegen_or(frame, is_x_num, is_x_int, is_x_float);

    codegen_emit("EQ %s%s %s%s string@int\n", frame_prefix(frame), is_y_int, frame_prefix(frame), type_y);
    codegen_emit("EQ %s%s %s%s string@float\n", frame_prefix(frame), is_y_float, frame_prefix(frame), type_y);
    codegen_or(frame, is_y_num, is_y_int, is_y_float);

    codegen_and(frame, both_num, is_x_num, is_y_num);

    codegen_emit("JUMPIFEQ $gt_num_%d %s%s bool@true\n", id, frame_prefix(frame), both_num);

    codegen_emit("EXIT int@%d\n", RUNTIME_SEMANTIC_TYPE_ERROR);

    codegen_emit("LABEL $gt_num_%d\n", id);

    char x_conv[32], y_conv[32], x_conv_full[128], y_conv_full[128];
    sprintf(x_conv, "&conv_x%d", id);
    sprintf(y_conv, "&conv_y%d", id);
    codegen_defvar(frame, x_conv);
    codegen_defvar(frame, y_conv);

    sprintf(x_conv_full, "%s%s", frame_prefix(frame), x_conv);
    sprintf(y_conv_full, "%s%s", frame_prefix(frame), y_conv);

    char any_float[32];
    sprintf(any_float, "&any_float%d", id);
    codegen_defvar(frame, any_float);

    codegen_or(frame, any_float, is_x_float, is_y_float);

    codegen_emit("JUMPIFEQ $gt_intint_%d %s%s bool@false\n", id, frame_prefix(frame), any_float);

    codegen_emit("JUMPIFEQ $x_is_float_%d %s%s bool@true\n", id, frame_prefix(frame), is_x_float);
    codegen_emit("INT2FLOAT %s %s\n", x_conv_full, op_x);
    codegen_emit("JUMP $x_done_%d\n", id);
    codegen_emit("LABEL $x_is_float_%d\n", id);
    codegen_emit("MOVE %s %s\n", x_conv_full, op_x);
    codegen_emit("LABEL $x_done_%d\n", id);

    codegen_emit("JUMPIFEQ $y_is_float_%d %s%s bool@true\n", id, frame_prefix(frame), is_y_float);
    codegen_emit("INT2FLOAT %s %s\n", y_conv_full, op_y);
    codegen_emit("JUMP $gt_float_%d\n", id);
    codegen_emit("LABEL $y_is_float_%d\n", id);
    codegen_emit("MOVE %s %s\n", y_conv_full, op_y);

    codegen_emit("LABEL $gt_float_%d\n", id);
    codegen_binoperations("GT", frame, dst, x_conv_full, y_conv_full);
    codegen_emit("JUMP $gt_end_%d\n", id);

    codegen_emit("LABEL $gt_intint_%d\n", id);

    codegen_emit("INT2FLOAT %s %s\n", x_conv_full, op_x);
    codegen_emit("INT2FLOAT %s %s\n", y_conv_full, op_y);

    codegen_binoperations("GT", frame, dst, x_conv_full, y_conv_full);

    codegen_emit("LABEL $gt_end_%d\n", id);
}

void codegen_lt(FRAME_TYPE frame, const char *dst, const char *x, const char *y) {
    int id = codegen_new_tmp_id();

    char op_x[256], op_y[256];
    codegen_format_operand_raw(frame, x, op_x);
    codegen_format_operand_raw(frame, y, op_y);

    char type_x[32], type_y[32];
    sprintf(type_x, "&type_x%d", id);
    sprintf(type_y, "&type_y%d", id);
    codegen_defvar(frame, type_x);
    codegen_defvar(frame, type_y);

    codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_x, op_x);
    codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_y, op_y);

    char is_x_int[32], is_y_int[32], is_x_float[32], is_y_float[32];
    char is_x_num[32], is_y_num[32], both_num[32];

    sprintf(is_x_int, "&is_x_int%d", id);
    sprintf(is_y_int, "&is_y_int%d", id);
    sprintf(is_x_float, "&is_x_float%d", id);
    sprintf(is_y_float, "&is_y_float%d", id);
    sprintf(is_x_num, "&is_x_num%d", id);
    sprintf(is_y_num, "&is_y_num%d", id);
    sprintf(both_num, "&both_num%d", id);

    codegen_defvar(frame, is_x_int);
    codegen_defvar(frame, is_y_int);
    codegen_defvar(frame, is_x_float);
    codegen_defvar(frame, is_y_float);
    codegen_defvar(frame, is_x_num);
    codegen_defvar(frame, is_y_num);
    codegen_defvar(frame, both_num);

    codegen_emit("EQ %s%s %s%s string@int\n", frame_prefix(frame), is_x_int, frame_prefix(frame), type_x);
    codegen_emit("EQ %s%s %s%s string@float\n", frame_prefix(frame), is_x_float, frame_prefix(frame), type_x);
    codegen_or(frame, is_x_num, is_x_int, is_x_float);

    codegen_emit("EQ %s%s %s%s string@int\n", frame_prefix(frame), is_y_int, frame_prefix(frame), type_y);
    codegen_emit("EQ %s%s %s%s string@float\n", frame_prefix(frame), is_y_float, frame_prefix(frame), type_y);
    codegen_or(frame, is_y_num, is_y_int, is_y_float);

    codegen_and(frame, both_num, is_x_num, is_y_num);

    codegen_emit("JUMPIFEQ $lt_num_%d %s%s bool@true\n", id, frame_prefix(frame), both_num);

    codegen_emit("EXIT int@%d\n", RUNTIME_SEMANTIC_TYPE_ERROR);

    codegen_emit("LABEL $lt_num_%d\n", id);

    char x_conv[32], y_conv[32], x_conv_full[128], y_conv_full[128];
    sprintf(x_conv, "&conv_x%d", id);
    sprintf(y_conv, "&conv_y%d", id);
    codegen_defvar(frame, x_conv);
    codegen_defvar(frame, y_conv);

    sprintf(x_conv_full, "%s%s", frame_prefix(frame), x_conv);
    sprintf(y_conv_full, "%s%s", frame_prefix(frame), y_conv);

    char any_float[32];
    sprintf(any_float, "&any_float%d", id);
    codegen_defvar(frame, any_float);

    codegen_or(frame, any_float, is_x_float, is_y_float);

    codegen_emit("JUMPIFEQ $lt_intint_%d %s%s bool@false\n", id, frame_prefix(frame), any_float);

    codegen_emit("JUMPIFEQ $x_is_float_%d %s%s bool@true\n", id, frame_prefix(frame), is_x_float);
    codegen_emit("INT2FLOAT %s %s\n", x_conv_full, op_x);
    codegen_emit("JUMP $x_done_%d\n", id);
    codegen_emit("LABEL $x_is_float_%d\n", id);
    codegen_emit("MOVE %s %s\n", x_conv_full, op_x);
    codegen_emit("LABEL $x_done_%d\n", id);

    codegen_emit("JUMPIFEQ $y_is_float_%d %s%s bool@true\n", id, frame_prefix(frame), is_y_float);
    codegen_emit("INT2FLOAT %s %s\n", y_conv_full, op_y);
    codegen_emit("JUMP $lt_float_%d\n", id);
    codegen_emit("LABEL $y_is_float_%d\n", id);
    codegen_emit("MOVE %s %s\n", y_conv_full, op_y);

    codegen_emit("LABEL $lt_float_%d\n", id);
    codegen_binoperations("LT", frame, dst, x_conv_full, y_conv_full);
    codegen_emit("JUMP $lt_end_%d\n", id);

    codegen_emit("LABEL $lt_intint_%d\n", id);

    codegen_emit("INT2FLOAT %s %s\n", x_conv_full, op_x);
    codegen_emit("INT2FLOAT %s %s\n", y_conv_full, op_y);

    codegen_binoperations("LT", frame, dst, x_conv_full, y_conv_full);

    codegen_emit("LABEL $lt_end_%d\n", id);
}

void codegen_and(FRAME_TYPE frame, const char *dst, const char *x, const char *y) {
    codegen_binoperations("AND", frame, dst, x, y);
}

void codegen_or(FRAME_TYPE frame, const char *dst, const char *x, const char *y) {
    codegen_binoperations("OR", frame, dst, x, y);
}


void codegen_not(FRAME_TYPE frame, const char *dst, const char *x) {
    codegen_unoperations("NOT", frame, dst, x);
}

void codegen_int2float(FRAME_TYPE frame, const char *dst, const char *x) {
    codegen_unoperations("INT2FLOAT", frame, dst, x);
}

void codegen_float2int(FRAME_TYPE frame, const char *dst, const char *x) {
    codegen_unoperations("FLOAT2INT", frame, dst, x);
}

void codegen_int2char(FRAME_TYPE frame, const char *dst, const char *x) {
    codegen_unoperations("INT2CHAR", frame, dst, x);
}

void codegen_stri2int(FRAME_TYPE frame, const char *dst, const char *x, const char *y) {
    codegen_binoperations("STRI2INT", frame, dst, x, y);
}

void codegen_float2str(FRAME_TYPE frame, const char *dst, const char *x) {
    codegen_unoperations("FLOAT2STR", frame, dst, x);
}

void codegen_int2str(FRAME_TYPE frame, const char *dst, const char *x) {
    codegen_unoperations("INT2STR", frame, dst, x);
}

void codegen_concat(FRAME_TYPE frame, const char *dst, const char *s1, const char *s2) {
    codegen_binoperations("CONCAT", frame, dst, s1, s2);
}

void codegen_strlen(FRAME_TYPE frame, const char *dst, const char *src) {
    codegen_unoperations("STRLEN", frame, dst, src);
}

void codegen_getchar(FRAME_TYPE frame, const char *dst, const char *str, const char *index) {
    codegen_binoperations("GETCHAR", frame, dst, str, index);
}

void codegen_setchar(FRAME_TYPE frame, const char *dst, const char *index, const char *new_char) {
    codegen_binoperations("SETCHAR", frame, dst, index, new_char);
}

void codegen_while_start(int label_id) {
    codegen_emit("LABEL $while_start_%d\n", label_id);
}

void codegen_while_condition(FRAME_TYPE frame, const char *condition, int label_id) {
    char op1[128];
    codegen_format_operand_raw(frame, condition, op1);

    codegen_emit("JUMPIFEQ $while_end_%d %s nil@nil\n", label_id, op1);


    int tmp_id = codegen_new_tmp_id();

    // getting type
    char type_var[32];
    sprintf(type_var, "&type_while%d", tmp_id);
    codegen_defvar(frame, type_var);
    codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_var, op1);

    // check if it is bool type
    char is_bool[32];
    sprintf(is_bool, "&is_bool_while%d", tmp_id);
    codegen_defvar(frame, is_bool);
    codegen_emit("EQ %s%s %s%s string@bool\n", frame_prefix(frame), is_bool, frame_prefix(frame), type_var);


    // if it is not bool, it must be true
    codegen_emit("JUMPIFNEQ $while_not_bool_check_%d %s%s bool@true\n", tmp_id, frame_prefix(frame), is_bool);


    // it is bool, now if it is false, jump to end
    codegen_emit("JUMPIFEQ $while_end_%d %s bool@false\n", label_id, op1);

    codegen_emit("LABEL $while_not_bool_check_%d\n", tmp_id);
}


void codegen_while_end(int label_id) {
    codegen_emit("JUMP $while_start_%d\n", label_id);
    codegen_emit("LABEL $while_end_%d\n", label_id);
}


void codegen_if(FRAME_TYPE frame, const char *condition, int label_id) {
    char op1[128];
    codegen_format_operand_raw(frame, condition, op1);
    codegen_emit("JUMPIFEQ $else_%d %s nil@nil\n", label_id, op1);

    int tmp_id = codegen_new_tmp_id();

    // type of condition
    char type_var[32];
    sprintf(type_var, "&type_if%d", tmp_id);
    codegen_defvar(frame, type_var);
    codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_var, op1);

    //check if it is bool
    char is_bool[32];
    sprintf(is_bool, "&is_bool_if%d", tmp_id);
    codegen_defvar(frame, is_bool);
    codegen_emit("EQ %s%s %s%s string@bool\n", frame_prefix(frame), is_bool, frame_prefix(frame), type_var);

    //if it is not bool, it must be true
    codegen_emit("JUMPIFNEQ $not_bool_check_%d %s%s bool@true\n", tmp_id, frame_prefix(frame), is_bool);

    //it is bool, now we check if condition is false
    codegen_emit("JUMPIFEQ $else_%d %s bool@false\n", label_id, op1);

    codegen_emit("LABEL $not_bool_check_%d\n", tmp_id);
}

void codegen_else(int label_id) {
    codegen_emit("JUMP $ifend_%d\n", label_id);
    codegen_emit("LABEL $else_%d\n", label_id);
}

void codegen_if_end(int label_id) {
    codegen_emit("LABEL $ifend_%d\n\n", label_id);
}

const char *codegen_arithmetic_expression(ExpressionTreePtr expression, FRAME_TYPE frame) {
    if (expression == NULL) {
        exit_internal_error();
    }

    char tmp_name[64];

    switch (expression->type) {
        case NUMBER_INT: {
            sprintf(tmp_name, "&tmp%d", codegen_new_tmp_id());
            codegen_defvar(frame, tmp_name);

            char lit_buf[64];

            snprintf(lit_buf, sizeof(lit_buf), "int@%lld", (long long) expression->data.num_value);

            codegen_emit("MOVE %s%s %s\n", frame_prefix(frame), tmp_name, lit_buf);
            break;
        }

        case NUMBER_FLOAT: {
            sprintf(tmp_name, "&tmp%d", codegen_new_tmp_id());
            codegen_defvar(frame, tmp_name);

            char lit_buf[64];

            snprintf(lit_buf, sizeof(lit_buf), "float@%a", expression->data.num_value);

            codegen_emit("MOVE %s%s %s\n", frame_prefix(frame), tmp_name, lit_buf);
            break;
        }

        case STRING: {
            sprintf(tmp_name, "&tmp%d", codegen_new_tmp_id());
            codegen_defvar(frame, tmp_name);

            const char *raw_string = expression->data.str_value;

            char *escaped_content = codegen_escape_string(raw_string);
            if (!escaped_content) {
                exit_internal_error();
            }

            char *literal_buffer = malloc(7 + strlen(escaped_content) + 1);
            if (!literal_buffer) {
                free(escaped_content);
                exit_internal_error();
            }

            sprintf(literal_buffer, "string@%s", escaped_content);
            free(escaped_content);

            codegen_emit("MOVE %s%s %s\n", frame_prefix(frame), tmp_name, literal_buffer);

            free(literal_buffer);
            break;
        }

        case BOOLEAN: {
            sprintf(tmp_name, "&tmp%d", codegen_new_tmp_id());
            codegen_defvar(frame, tmp_name);

            const char *bool_str = expression->data.bool_value ? "true" : "false";
            codegen_move(frame, tmp_name, bool_str);
            break;
        }

        case NULL_VALUE: {
            sprintf(tmp_name, "&tmp%d", codegen_new_tmp_id());
            codegen_defvar(frame, tmp_name);

            codegen_move(frame, tmp_name, "nil");
            break;
        }

        case VARIABLE: {
            sprintf(tmp_name, "&tmp%d", codegen_new_tmp_id());
            codegen_defvar(frame, tmp_name);

            codegen_move(frame, tmp_name, expression->data.var_name);
            break;
        }

        case TYPE:
            sprintf(tmp_name, "&tmp%d", codegen_new_tmp_id());
            codegen_defvar(frame, tmp_name);
            char *typestr = NULL;
            if (strcmp(expression->data.type_name, "Null") == 0) {
                typestr = "string@nil";
            } else if (strcmp(expression->data.type_name, "Bool") == 0) {
                typestr = "string@bool";
            } else if (strcmp(expression->data.type_name, "Num") == 0) {
                typestr = "string@int";
            } else if (strcmp(expression->data.type_name, "String") == 0) {
                typestr = "string@string";
            }
            codegen_move(frame, tmp_name, typestr);
            break;
        case BUILDIN_FUNCALL:
        case FUNCALL:
            if (!expression->data.function_ptr || !expression->data.function_ptr->function_name) {
                exit_internal_error();
            }

            FunctionCallPtr call = expression->data.function_ptr;
            const char *func_name = call->function_name;
            ListPtr args = call->arguments;


            if (strcmp(func_name, "length") == 0 && expression->type == BUILDIN_FUNCALL) {
                if (!args || !args->first) {
                    exit_internal_error();
                }

                ExpressionTreePtr arg_expr = (ExpressionTreePtr) args->first->data;
                const char *arg_val = codegen_arithmetic_expression(arg_expr, frame);

                //TYPE CHECK START
                int id = codegen_new_tmp_id();
                char type_var[32], is_str[32];

                sprintf(type_var, "&type_len%d", id);
                sprintf(is_str, "&is_str_len%d", id);
                codegen_defvar(frame, type_var);
                codegen_defvar(frame, is_str);

                codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_var, arg_val);

                codegen_emit("EQ %s%s %s%s string@string\n", frame_prefix(frame), is_str, frame_prefix(frame),
                             type_var);

                codegen_emit("JUMPIFEQ $len_ok_%d %s%s bool@true\n", id, frame_prefix(frame), is_str);

                codegen_emit("EXIT int@%d\n", RUNTIME_SEMANTIC_BUILDIN_TYPE_ERROR);

                codegen_emit("LABEL $len_ok_%d\n", id);
                //TYPE CHECK END

                sprintf(tmp_name, "&tmp%d", codegen_new_tmp_id());
                codegen_defvar(frame, tmp_name);
                codegen_strlen(frame, tmp_name, arg_val);
                codegen_int2float(frame, tmp_name, tmp_name);

                free((void *) arg_val);
            } else if (strcmp(func_name, "ord") == 0 && expression->type == BUILDIN_FUNCALL) {
                if (!args || !args->first || !args->first->next) {
                    exit_internal_error();
                }

                ExpressionTreePtr arg1_expr = (ExpressionTreePtr) args->first->data;
                ExpressionTreePtr arg2_expr = (ExpressionTreePtr) args->first->next->data;

                const char *arg1_val = codegen_arithmetic_expression(arg1_expr, frame);
                const char *arg2_val = codegen_arithmetic_expression(arg2_expr, frame);


                //TYPE CHECK START
                int id = codegen_new_tmp_id();
                char type_s[32], type_i[32], is_s_str[32], is_i_int[32], is_i_float[32], is_i_num[32], types_ok[32];

                sprintf(type_s, "&type_s_ord%d", id);
                sprintf(type_i, "&type_i_ord%d", id);
                sprintf(is_s_str, "&is_s_str_ord%d", id);
                sprintf(is_i_int, "&is_i_int_ord%d", id);
                sprintf(is_i_float, "&is_i_float_ord%d", id);
                sprintf(is_i_num, "&is_i_num_ord%d", id);
                sprintf(types_ok, "&types_ok_ord%d", id);

                codegen_defvar(frame, type_s);
                codegen_defvar(frame, type_i);
                codegen_defvar(frame, is_s_str);
                codegen_defvar(frame, is_i_int);
                codegen_defvar(frame, is_i_float);
                codegen_defvar(frame, is_i_num);
                codegen_defvar(frame, types_ok);

                codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_s, arg1_val);
                codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_i, arg2_val);

                codegen_emit("EQ %s%s %s%s string@string\n", frame_prefix(frame), is_s_str, frame_prefix(frame),
                             type_s);

                codegen_emit("EQ %s%s %s%s string@int\n", frame_prefix(frame), is_i_int, frame_prefix(frame), type_i);
                codegen_emit("EQ %s%s %s%s string@float\n", frame_prefix(frame), is_i_float, frame_prefix(frame),
                             type_i);
                codegen_or(frame, is_i_num, is_i_int, is_i_float);

                codegen_and(frame, types_ok, is_s_str, is_i_num);

                codegen_emit("JUMPIFEQ $ord_type_ok_%d %s%s bool@true\n", id, frame_prefix(frame), types_ok);
                codegen_emit("EXIT int@%d\n", RUNTIME_SEMANTIC_BUILDIN_TYPE_ERROR);
                codegen_emit("LABEL $ord_type_ok_%d\n", id);

                char is_i_integer[32];
                sprintf(is_i_integer, "&is_i_integer_ord%d", id);
                codegen_defvar(frame, is_i_integer);
                codegen_emit("ISINT %s%s %s\n", frame_prefix(frame), is_i_integer, arg2_val);

                codegen_emit("JUMPIFEQ $ord_int_ok_%d %s%s bool@true\n", id, frame_prefix(frame), is_i_integer);
                codegen_emit("EXIT int@%d\n", RUNTIME_SEMANTIC_TYPE_ERROR);
                codegen_emit("LABEL $ord_int_ok_%d\n", id);
                //TYPE CHECK END

                char i_conv_name[32], i_conv_full[128];
                sprintf(i_conv_name, "&conv_i_ord%d", id);
                codegen_defvar(frame, i_conv_name);
                sprintf(i_conv_full, "%s%s", frame_prefix(frame), i_conv_name);

                codegen_emit("JUMPIFEQ $ord_convert_%d %s%s bool@true\n", id, frame_prefix(frame), is_i_float);

                codegen_emit("MOVE %s %s\n", i_conv_full, arg2_val);
                codegen_emit("JUMP $ord_convert_done_%d\n", id);

                codegen_emit("LABEL $ord_convert_%d\n", id);
                codegen_emit("FLOAT2INT %s %s\n", i_conv_full, arg2_val);

                codegen_emit("LABEL $ord_convert_done_%d\n", id);

                sprintf(tmp_name, "&tmp%d", codegen_new_tmp_id());
                codegen_defvar(frame, tmp_name);

                char len_var_name[32], len_var_full[128];
                sprintf(len_var_name, "&len_ord%d", id);
                codegen_defvar(frame, len_var_name);
                sprintf(len_var_full, "%s%s", frame_prefix(frame), len_var_name);
                codegen_strlen(frame, len_var_name, arg1_val);

                // boundaries check
                char cmp_res_name[32], cmp_res_full[128];
                sprintf(cmp_res_name, "&cmp_ord%d", id);
                codegen_defvar(frame, cmp_res_name);
                sprintf(cmp_res_full, "%s%s", frame_prefix(frame), cmp_res_name);

                // is index < 0
                codegen_emit("LT %s %s int@0\n", cmp_res_full, i_conv_full);
                codegen_emit("JUMPIFEQ $ord_ret_zero_%d %s bool@true\n", id, cmp_res_full);

                // is index < length
                codegen_emit("LT %s %s %s\n", cmp_res_full, i_conv_full, len_var_full);
                codegen_emit("JUMPIFEQ $ord_do_calc_%d %s bool@true\n", id, cmp_res_full);


                codegen_emit("LABEL $ord_ret_zero_%d\n", id);
                codegen_emit("MOVE %s%s float@0x0p+0\n", frame_prefix(frame), tmp_name);
                codegen_emit("JUMP $ord_end_%d\n", id);

                codegen_emit("LABEL $ord_do_calc_%d\n", id);
                codegen_stri2int(frame, tmp_name, arg1_val, i_conv_full);
                codegen_int2float(frame, tmp_name, tmp_name);

                codegen_emit("LABEL $ord_end_%d\n", id);

                free((void *) arg1_val);
                free((void *) arg2_val);
            } else if (strcmp(func_name, "chr") == 0 && expression->type == BUILDIN_FUNCALL) {
                if (!args || !args->first) {
                    exit_internal_error();
                }

                ExpressionTreePtr arg_expr = (ExpressionTreePtr) args->first->data;
                const char *arg_val = codegen_arithmetic_expression(arg_expr, frame);


                int id = codegen_new_tmp_id();
                char type_i[32], is_i_int[32], is_i_float[32], is_i_num[32];

                sprintf(type_i, "&type_i_chr%d", id);
                sprintf(is_i_int, "&is_i_int_chr%d", id);
                sprintf(is_i_float, "&is_i_float_chr%d", id);
                sprintf(is_i_num, "&is_i_num_chr%d", id);

                codegen_defvar(frame, type_i);
                codegen_defvar(frame, is_i_int);
                codegen_defvar(frame, is_i_float);
                codegen_defvar(frame, is_i_num);

                codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_i, arg_val);

                // int or float?
                codegen_emit("EQ %s%s %s%s string@int\n", frame_prefix(frame), is_i_int, frame_prefix(frame), type_i);
                codegen_emit("EQ %s%s %s%s string@float\n", frame_prefix(frame), is_i_float, frame_prefix(frame),
                             type_i);
                codegen_or(frame, is_i_num, is_i_int, is_i_float);

                // not int or float -> error code 25
                codegen_emit("JUMPIFEQ $chr_type_ok_%d %s%s bool@true\n", id, frame_prefix(frame), is_i_num);
                codegen_emit("EXIT int@%d\n", RUNTIME_SEMANTIC_BUILDIN_TYPE_ERROR); // 25

                codegen_emit("LABEL $chr_type_ok_%d\n", id);


                char i_conv_name[32], i_conv_full[128];
                sprintf(i_conv_name, "&conv_i_chr%d", id);
                codegen_defvar(frame, i_conv_name);
                sprintf(i_conv_full, "%s%s", frame_prefix(frame), i_conv_name);

                // is it float?
                codegen_emit("JUMPIFEQ $chr_is_float_%d %s%s bool@true\n", id, frame_prefix(frame), is_i_float);

                // int branch
                codegen_emit("MOVE %s %s\n", i_conv_full, arg_val);
                codegen_emit("JUMP $chr_do_op_%d\n", id);

                // float branch
                codegen_emit("LABEL $chr_is_float_%d\n", id);

                char is_integer_check[32];
                sprintf(is_integer_check, "&is_int_chr_check%d", id);
                codegen_defvar(frame, is_integer_check);

                // is there a decimal part
                codegen_emit("ISINT %s%s %s\n", frame_prefix(frame), is_integer_check, arg_val);
                codegen_emit("JUMPIFEQ $chr_float_ok_%d %s%s bool@true\n", id, frame_prefix(frame), is_integer_check);

                // it has a decimal part
                codegen_emit("EXIT int@%d\n", RUNTIME_SEMANTIC_TYPE_ERROR); // 26

                codegen_emit("LABEL $chr_float_ok_%d\n", id);

                // conversion float - > int
                codegen_emit("FLOAT2INT %s %s\n", i_conv_full, arg_val);


                // int2char operation
                codegen_emit("LABEL $chr_do_op_%d\n", id);

                sprintf(tmp_name, "&tmp%d", codegen_new_tmp_id());
                codegen_defvar(frame, tmp_name);

                codegen_int2char(frame, tmp_name, i_conv_full);

                free((void *) arg_val);
            } else if (strcmp(func_name, "read_num") == 0 && expression->type == BUILDIN_FUNCALL) {
                sprintf(tmp_name, "&tmp%d", codegen_new_tmp_id());
                codegen_defvar(frame, tmp_name);
                codegen_read(frame, tmp_name, "float");
            } else if (strcmp(func_name, "read_str") == 0 && expression->type == BUILDIN_FUNCALL) {
                sprintf(tmp_name, "&tmp%d", codegen_new_tmp_id());
                codegen_defvar(frame, tmp_name);
                codegen_read(frame, tmp_name, "string");
            } else if (strcmp(func_name, "write") == 0 && expression->type == BUILDIN_FUNCALL) {
                if (!args || !args->first) {
                    exit_internal_error();
                }

                ExpressionTreePtr arg_expr = (ExpressionTreePtr) args->first->data;
                const char *arg_val = codegen_arithmetic_expression(arg_expr, frame);

                codegen_write(frame, arg_val);

                sprintf(tmp_name, "&tmp%d", codegen_new_tmp_id());
                codegen_defvar(frame, tmp_name);
                codegen_move(frame, tmp_name, "nil");

                free((void *) arg_val);
            } else if (strcmp(func_name, "floor") == 0 && expression->type == BUILDIN_FUNCALL) {
                if (!args || !args->first) {
                    exit_internal_error();
                }

                ExpressionTreePtr arg_expr = (ExpressionTreePtr) args->first->data;
                const char *arg_val = codegen_arithmetic_expression(arg_expr, frame);

                //TYPE CHECK START
                int id = codegen_new_tmp_id();
                char type_var[32], is_int[32], is_float[32], is_num[32];

                sprintf(type_var, "&type_floor%d", id);
                sprintf(is_int, "&is_int_floor%d", id);
                sprintf(is_float, "&is_float_floor%d", id);
                sprintf(is_num, "&is_num_floor%d", id);
                codegen_defvar(frame, type_var);
                codegen_defvar(frame, is_int);
                codegen_defvar(frame, is_float);
                codegen_defvar(frame, is_num);

                codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_var, arg_val);

                codegen_emit("EQ %s%s %s%s string@int\n", frame_prefix(frame), is_int, frame_prefix(frame), type_var);
                codegen_emit("EQ %s%s %s%s string@float\n", frame_prefix(frame), is_float, frame_prefix(frame),
                             type_var);

                codegen_or(frame, is_num, is_int, is_float);

                codegen_emit("JUMPIFEQ $floor_ok_%d %s%s bool@true\n", id, frame_prefix(frame), is_num);

                codegen_emit("EXIT int@%d\n", RUNTIME_SEMANTIC_BUILDIN_TYPE_ERROR);

                codegen_emit("LABEL $floor_ok_%d\n", id);
                //TYPE CHECK END

                char operand_for_floor_name[64];
                char operand_for_floor_full[128];
                sprintf(operand_for_floor_name, "&floor_op%d", id);
                codegen_defvar(frame, operand_for_floor_name);
                sprintf(operand_for_floor_full, "%s%s", frame_prefix(frame), operand_for_floor_name);

                codegen_emit("JUMPIFEQ $floor_is_float_%d %s%s bool@true\n",
                             id, frame_prefix(frame), is_float);

                codegen_int2float(frame, operand_for_floor_name, arg_val);
                codegen_emit("JUMP $floor_do_op_%d\n", id);

                codegen_emit("LABEL $floor_is_float_%d\n", id);
                codegen_emit("MOVE %s %s\n", operand_for_floor_full, arg_val);

                codegen_emit("LABEL $floor_do_op_%d\n", id);

                sprintf(tmp_name, "&tmp%d", codegen_new_tmp_id());
                codegen_defvar(frame, tmp_name);

                char tmp_int_res_name[64];
                char tmp_int_res_full[128];
                sprintf(tmp_int_res_name, "&tmp_int_res%d", id);
                codegen_defvar(frame, tmp_int_res_name);
                sprintf(tmp_int_res_full, "%s%s", frame_prefix(frame), tmp_int_res_name);

                codegen_float2int(frame, tmp_int_res_name, operand_for_floor_full);

                codegen_int2float(frame, tmp_name, tmp_int_res_full);

                free((void *) arg_val);
            } else if (strcmp(func_name, "str") == 0 && expression->type == BUILDIN_FUNCALL) {
                if (!args || !args->first) {
                    exit_internal_error();
                }

                ExpressionTreePtr arg_expr = (ExpressionTreePtr) args->first->data;
                const char *arg_val = codegen_arithmetic_expression(arg_expr, frame);

                int str_label_id = codegen_new_tmp_id();
                char type_var[64];
                sprintf(type_var, "&type_str_%d", str_label_id);
                codegen_defvar(frame, type_var);

                codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_var, arg_val);

                sprintf(tmp_name, "&tmp%d", codegen_new_tmp_id());
                codegen_defvar(frame, tmp_name);

                codegen_emit("JUMPIFEQ $str_int_%d %s%s string@int\n", str_label_id, frame_prefix(frame), type_var);
                codegen_emit("JUMPIFEQ $str_float_%d %s%s string@float\n", str_label_id, frame_prefix(frame), type_var);
                codegen_emit("JUMPIFEQ $str_nil_%d %s%s string@nil\n", str_label_id, frame_prefix(frame), type_var);
                codegen_emit("JUMPIFEQ $str_string_%d %s%s string@string\n", str_label_id, frame_prefix(frame),
                             type_var);

                codegen_move(frame, tmp_name, "nil");
                codegen_emit("JUMP $str_end_%d\n", str_label_id);

                codegen_emit("LABEL $str_int_%d\n", str_label_id);
                codegen_int2str(frame, tmp_name, arg_val);
                codegen_emit("JUMP $str_end_%d\n", str_label_id);

                codegen_emit("LABEL $str_float_%d\n", str_label_id);

                char is_integer[32];
                sprintf(is_integer, "&is_int_str%d", str_label_id);
                codegen_defvar(frame, is_integer);

                // check if float has .00
                codegen_emit("ISINT %s%s %s\n", frame_prefix(frame), is_integer, arg_val);
                codegen_emit("JUMPIFEQ $str_float_as_int_%d %s%s bool@true\n", str_label_id, frame_prefix(frame),
                             is_integer);
                codegen_float2str(frame, tmp_name, arg_val);
                codegen_emit("JUMP $str_end_%d\n", str_label_id);

                codegen_emit("LABEL $str_float_as_int_%d\n", str_label_id);

                char tmp_int_conv[32];
                char tmp_int_full[128];
                sprintf(tmp_int_conv, "&tmp_conv_int_str%d", str_label_id);
                codegen_defvar(frame, tmp_int_conv);
                sprintf(tmp_int_full, "%s%s", frame_prefix(frame), tmp_int_conv);

                codegen_float2int(frame, tmp_int_conv, arg_val); // float(5.0) -> int(5)
                codegen_int2str(frame, tmp_name, tmp_int_full); // int(5) -> string("5")

                codegen_emit("JUMP $str_end_%d\n", str_label_id);

                codegen_emit("LABEL $str_nil_%d\n", str_label_id);
                codegen_move(frame, tmp_name, "nil");
                codegen_emit("JUMP $str_end_%d\n", str_label_id);

                codegen_emit("LABEL $str_string_%d\n", str_label_id);
                codegen_move(frame, tmp_name, arg_val);

                codegen_emit("LABEL $str_end_%d\n", str_label_id);

                free((void *) arg_val);
            } else if (strcmp(func_name, "substring") == 0 && expression->type == BUILDIN_FUNCALL) {
                if (!args || !args->first || !args->first->next || !args->first->next->next) {
                    exit_internal_error();
                }

                ExpressionTreePtr arg1_expr = (ExpressionTreePtr) args->first->data;
                ExpressionTreePtr arg2_expr = (ExpressionTreePtr) args->first->next->data;
                ExpressionTreePtr arg3_expr = (ExpressionTreePtr) args->first->next->next->data;

                const char *arg1_val = codegen_arithmetic_expression(arg1_expr, frame); // s
                const char *arg2_val = codegen_arithmetic_expression(arg2_expr, frame); // i
                const char *arg3_val = codegen_arithmetic_expression(arg3_expr, frame); // j


                //TYPE CHECK START
                int id = codegen_new_tmp_id();
                char type_s[32], type_i[32], type_j[32];
                char is_s_str[32];
                char is_i_int[32], is_i_float[32], is_i_num[32];
                char is_j_int[32], is_j_float[32], is_j_num[32];
                char types_ok1[32], types_ok_final[32];

                sprintf(type_s, "&type_s_sub%d", id);
                sprintf(type_i, "&type_i_sub%d", id);
                sprintf(type_j, "&type_j_sub%d", id);
                sprintf(is_s_str, "&is_s_str_sub%d", id);
                sprintf(is_i_int, "&is_i_int_sub%d", id);
                sprintf(is_i_float, "&is_i_float_sub%d", id);
                sprintf(is_i_num, "&is_i_num_sub%d", id);
                sprintf(is_j_int, "&is_j_int_sub%d", id);
                sprintf(is_j_float, "&is_j_float_sub%d", id);
                sprintf(is_j_num, "&is_j_num_sub%d", id);
                sprintf(types_ok1, "&types_ok1_sub%d", id);
                sprintf(types_ok_final, "&types_ok_final_sub%d", id);

                codegen_defvar(frame, type_s);
                codegen_defvar(frame, type_i);
                codegen_defvar(frame, type_j);
                codegen_defvar(frame, is_s_str);
                codegen_defvar(frame, is_i_int);
                codegen_defvar(frame, is_i_float);
                codegen_defvar(frame, is_i_num);
                codegen_defvar(frame, is_j_int);
                codegen_defvar(frame, is_j_float);
                codegen_defvar(frame, is_j_num);
                codegen_defvar(frame, types_ok1);
                codegen_defvar(frame, types_ok_final);

                codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_s, arg1_val);
                codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_i, arg2_val);
                codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_j, arg3_val);

                codegen_emit("EQ %s%s %s%s string@string\n", frame_prefix(frame), is_s_str, frame_prefix(frame),
                             type_s);

                codegen_emit("EQ %s%s %s%s string@int\n", frame_prefix(frame), is_i_int, frame_prefix(frame), type_i);
                codegen_emit("EQ %s%s %s%s string@float\n", frame_prefix(frame), is_i_float, frame_prefix(frame),
                             type_i);
                codegen_or(frame, is_i_num, is_i_int, is_i_float);

                codegen_emit("EQ %s%s %s%s string@int\n", frame_prefix(frame), is_j_int, frame_prefix(frame), type_j);
                codegen_emit("EQ %s%s %s%s string@float\n", frame_prefix(frame), is_j_float, frame_prefix(frame),
                             type_j);
                codegen_or(frame, is_j_num, is_j_int, is_j_float);

                codegen_and(frame, types_ok1, is_s_str, is_i_num);
                codegen_and(frame, types_ok_final, types_ok1, is_j_num);

                codegen_emit("JUMPIFEQ $sub_type_ok_%d %s%s bool@true\n", id, frame_prefix(frame), types_ok_final);
                codegen_emit("EXIT int@%d\n", RUNTIME_SEMANTIC_BUILDIN_TYPE_ERROR);
                codegen_emit("LABEL $sub_type_ok_%d\n", id);

                char is_i_integer[32], is_j_integer[32], integers_ok[32];
                sprintf(is_i_integer, "&is_i_integer_sub%d", id);
                sprintf(is_j_integer, "&is_j_integer_sub%d", id);
                sprintf(integers_ok, "&integer_ok_sub%d", id);
                codegen_defvar(frame, is_i_integer);
                codegen_defvar(frame, is_j_integer);
                codegen_defvar(frame, integers_ok);

                codegen_emit("ISINT %s%s %s\n", frame_prefix(frame), is_i_integer, arg2_val);
                codegen_emit("ISINT %s%s %s\n", frame_prefix(frame), is_j_integer, arg3_val);
                codegen_and(frame, integers_ok, is_i_integer, is_j_integer);

                codegen_emit("JUMPIFEQ $sub_int_ok_%d %s%s bool@true\n", id, frame_prefix(frame), integers_ok);
                codegen_emit("EXIT int@%d\n", RUNTIME_SEMANTIC_TYPE_ERROR);
                codegen_emit("LABEL $sub_int_ok_%d\n", id);
                //TYPE CHECK END


                const char **arg_values = malloc(sizeof(char *) * 3);
                if (!arg_values) {
                    free((void *) arg1_val);
                    free((void *) arg2_val);
                    free((void *) arg3_val);
                    exit_internal_error();
                }
                arg_values[0] = strdup(arg1_val);
                free((void *) arg1_val);
                if (!arg_values[0]) {
                    free(arg_values);
                    exit_internal_error();
                }
                arg_values[1] = strdup(arg2_val);
                free((void *) arg2_val);
                if (!arg_values[1]) {
                    free((void *) arg_values[0]);
                    free(arg_values);
                    exit_internal_error();
                }
                arg_values[2] = strdup(arg3_val);
                free((void *) arg3_val);
                if (!arg_values[2]) {
                    free((void *) arg_values[0]);
                    free((void *) arg_values[1]);
                    free(arg_values);
                    exit_internal_error();
                }

                sprintf(tmp_name, "&tmp%d", codegen_new_tmp_id());
                codegen_defvar(frame, tmp_name);

                codegen_function_call("$$substring", tmp_name, arg_values, 3);

                free((void *) arg_values[0]);
                free((void *) arg_values[1]);
                free((void *) arg_values[2]);
                free(arg_values);
            } else if (strcmp(func_name, "strcmp") == 0 && expression->type == BUILDIN_FUNCALL) {
                if (!args || !args->first || !args->first->next) {
                    exit_internal_error();
                }

                ExpressionTreePtr arg1_expr = (ExpressionTreePtr) args->first->data;
                ExpressionTreePtr arg2_expr = (ExpressionTreePtr) args->first->next->data;

                const char *arg1_val = codegen_arithmetic_expression(arg1_expr, frame); // s1
                const char *arg2_val = codegen_arithmetic_expression(arg2_expr, frame); // s2


                //TYPE CHECK START
                int id = codegen_new_tmp_id();
                char type_s1[32], type_s2[32], is_s1_str[32], is_s2_str[32], types_ok[32];

                sprintf(type_s1, "&type_s1_cmp%d", id);
                sprintf(type_s2, "&type_s2_cmp%d", id);
                sprintf(is_s1_str, "&is_s1_str_cmp%d", id);
                sprintf(is_s2_str, "&is_s2_str_cmp%d", id);
                sprintf(types_ok, "&types_ok_cmp%d", id);

                codegen_defvar(frame, type_s1);
                codegen_defvar(frame, type_s2);
                codegen_defvar(frame, is_s1_str);
                codegen_defvar(frame, is_s2_str);
                codegen_defvar(frame, types_ok);

                codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_s1, arg1_val);
                codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_s2, arg2_val);

                codegen_emit("EQ %s%s %s%s string@string\n", frame_prefix(frame), is_s1_str, frame_prefix(frame),
                             type_s1);
                codegen_emit("EQ %s%s %s%s string@string\n", frame_prefix(frame), is_s2_str, frame_prefix(frame),
                             type_s2);

                codegen_and(frame, types_ok, is_s1_str, is_s2_str);

                codegen_emit("JUMPIFEQ $cmp_ok_%d %s%s bool@true\n", id, frame_prefix(frame), types_ok);
                codegen_emit("EXIT int@%d\n", RUNTIME_SEMANTIC_BUILDIN_TYPE_ERROR);
                codegen_emit("LABEL $cmp_ok_%d\n", id);
                //TYPE CHECK END


                const char **arg_values = malloc(sizeof(char *) * 2);
                if (!arg_values) {
                    free((void *) arg1_val);
                    free((void *) arg2_val);
                    exit_internal_error();
                }
                arg_values[0] = strdup(arg1_val);
                free((void *) arg1_val);
                if (!arg_values[0]) {
                    free(arg_values);
                    exit_internal_error();
                }
                arg_values[1] = strdup(arg2_val);
                free((void *) arg2_val);
                if (!arg_values[1]) {
                    free((void *) arg_values[0]);
                    free(arg_values);
                    exit_internal_error();
                }

                sprintf(tmp_name, "&tmp%d", codegen_new_tmp_id());
                codegen_defvar(frame, tmp_name);

                codegen_function_call("$$strcmp", tmp_name, arg_values, 2);

                codegen_int2float(frame, tmp_name, tmp_name);

                free((void *) arg_values[0]);
                free((void *) arg_values[1]);
                free(arg_values);
            } else {
                int arg_count = 0;
                for (ListNode *n = args ? args->first : NULL; n; n = n->next)
                    arg_count++;

                const char **arg_values = malloc(sizeof(char *) * arg_count);
                if (!arg_values) {
                    exit_internal_error();
                }

                int index = 0;
                for (ListNode *n = args ? args->first : NULL; n; n = n->next, index++) {
                    ExpressionTreePtr arg_expr = (ExpressionTreePtr) n->data;

                    const char *arg_val = codegen_arithmetic_expression(arg_expr, frame);
                    arg_values[index] = strdup(arg_val);
                    free((void *) arg_val);

                    if (arg_values[index] == NULL) {
                        for (int i = 0; i < index; i++) free((void *) arg_values[i]);
                        free(arg_values);
                        exit_internal_error();
                    }
                }

                sprintf(tmp_name, "&tmp%d", codegen_new_tmp_id());
                codegen_defvar(frame, tmp_name);

                codegen_function_call(func_name, tmp_name, arg_values, arg_count);

                for (int i = 0; i < arg_count; i++) {
                    free((void *) arg_values[i]);
                }
                free(arg_values);
            }
            break;

        case OPERATOR: {
            if (expression->data.operator_type != OT_ASSIGN/* &&
                expression->data.operator_type != OT_PLUS_ASSIGN &&
                expression->data.operator_type != OT_MINUS_ASSIGN*/) {
                const char *left = codegen_arithmetic_expression(expression->left, frame);
                const char *right = codegen_arithmetic_expression(expression->right, frame);

                sprintf(tmp_name, "&tmp%d", codegen_new_tmp_id());
                codegen_defvar(frame, tmp_name);

                switch (expression->data.operator_type) {
                    case OT_PLUS:
                        codegen_add(frame, tmp_name, left, right);
                        break;
                    case OT_MINUS:
                        codegen_sub(frame, tmp_name, left, right);
                        break;
                    case OT_MULTIPLY:
                        codegen_mul(frame, tmp_name, left, right);
                        break;
                    case OT_DIVIDE:
                        codegen_div(frame, tmp_name, left, right);
                        break;
                    case OT_EQUAL:
                        codegen_eq(frame, tmp_name, left, right);
                        break;
                    case OT_NOT_EQUAL:
                        codegen_eq(frame, tmp_name, left, right);
                        codegen_not(frame, tmp_name, tmp_name);
                        break;
                    case OT_LESS:
                        codegen_lt(frame, tmp_name, left, right);
                        break;
                    case OT_GREATER:
                        codegen_gt(frame, tmp_name, left, right);
                        break;
                    case OT_LESS_EQUAL:
                        // a <= b → NOT(a > b)
                        codegen_gt(frame, tmp_name, left, right);
                        codegen_not(frame, tmp_name, tmp_name);
                        break;
                    case OT_GREATER_EQUAL:
                        // a >= b → NOT(a < b)
                        codegen_lt(frame, tmp_name, left, right);
                        codegen_not(frame, tmp_name, tmp_name);
                        break;

                    case OT_IS: {
                        int is_num_check = 0;
                        if (expression->right->type == TYPE && strcmp(expression->right->data.type_name, "Num") == 0) {
                            is_num_check = 1;
                        }

                        char type_var[64];
                        int tmp_id = codegen_new_tmp_id();
                        sprintf(type_var, "&type%d", tmp_id);
                        codegen_defvar(frame, type_var);

                        codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_var, left);

                        if (is_num_check) {
                            char is_int[64], is_float[64];
                            sprintf(is_int, "&is_int%d", tmp_id);
                            sprintf(is_float, "&is_float%d", tmp_id);
                            codegen_defvar(frame, is_int);
                            codegen_defvar(frame, is_float);

                            codegen_emit("EQ %s%s %s%s string@int\n", frame_prefix(frame), is_int, frame_prefix(frame), type_var);
                            codegen_emit("EQ %s%s %s%s string@float\n", frame_prefix(frame), is_float, frame_prefix(frame), type_var);
                            codegen_emit("OR %s%s %s%s %s%s\n", frame_prefix(frame), tmp_name, frame_prefix(frame), is_int, frame_prefix(frame), is_float);
                        } else {
                            codegen_emit("EQ %s%s %s%s %s\n", frame_prefix(frame), tmp_name, frame_prefix(frame), type_var, right);
                        }
                        break;
                    }
                    default:
                        break;
                }
                free((void *) left);
                free((void *) right);
            } else {
                switch (expression->data.operator_type) {
                    case OT_ASSIGN: {
                        const char *right = codegen_arithmetic_expression(expression->right, frame);
                        const char *left = expression->left->data.var_name;
                        codegen_move(frame, left, right);

                        free((void *) right);
                        break;
                    }
                    /*case OT_PLUS_ASSIGN:{
                        const char* right = codegen_arithmetic_expression(expression->right, frame);
                        const char* left = expression->left->data.var_name;
                        codegen_add(frame, left, left, right);

                        free((void*)right);
                        break;
                    }
                    */
                    /*case OT_MINUS_ASSIGN:{
                        const char* right = codegen_arithmetic_expression(expression->right, frame);
                        const char* left = expression->left->data.var_name;
                        codegen_sub(frame, left, left, right);

                        free((void*)right);
                        break;
                    }
                    */
                    default:
                        break;
                }
            }
            break;
        }
        default:
        case UNKNOWN_TYPE: {
            exit_internal_error();
            break;
        }
    }
    char *full_name = malloc(64);
    if (!full_name) {
        exit_internal_error();
    }
    snprintf(full_name, 64, "%s%s", frame_prefix(frame), tmp_name);
    full_name[63] = '\0';
    return full_name;
}

void codegen_statement(StatementPtr statement, FRAME_TYPE frame) {
    if (statement == NULL) {
        exit_internal_error();
    }
    switch (statement->type) {
        case ST_VAR_DECL: {
            AssignStatementPtr s = (AssignStatementPtr) statement->data;
            if (!s || !s->var_name) {
                exit_internal_error();
            }

            codegen_defvar(frame, s->var_name);
            codegen_move(frame, s->var_name, "nil");
            break;
        }
        case ST_ASSIGN: {
            AssignStatementPtr s = (AssignStatementPtr) statement->data;
            if (!s || !s->var_name || !s->value) {
                exit_internal_error();
            }

            const char *rhs = codegen_arithmetic_expression(s->value, frame);
            codegen_move(frame, s->var_name, rhs);

            free((void *) rhs);
            break;
        }
        case ST_VAR_DECL_ASSIGN: {
            AssignStatementPtr s = (AssignStatementPtr) statement->data;
            if (!s || !s->var_name || !s->value) {
                exit_internal_error();
            }

            codegen_defvar(frame, s->var_name);

            const char *rhs = codegen_arithmetic_expression(s->value, frame);
            codegen_move(frame, s->var_name, rhs);

            free((void *) rhs);
            break;
        }
        case ST_COND_IF: {
            IfStatementPtr s = (IfStatementPtr) statement->data;
            if (!s || !s->condition || !s->statements) {
                exit_internal_error();
            }

            int id = ++g_if_label_counter;

            const char *cond = codegen_arithmetic_expression(s->condition, frame);

            codegen_if(frame, cond, id);

            free((void *) cond);

            for (ListNode *n = s->statements->first; n; n = n->next)
                codegen_statement((StatementPtr) n->data, frame);

            if (s->else_statements) {
                codegen_else(id);
                for (ListNode *n = s->else_statements->first; n; n = n->next)
                    codegen_statement((StatementPtr) n->data, frame);
            } else {
                codegen_emit("LABEL $else_%d\n", id);
            }


            codegen_if_end(id);
            break;
        }
        case ST_LOOP_WHILE: {
            WhileStatementPtr s = (WhileStatementPtr) statement->data;
            if (!s || !s->condition || !s->statements) {
                exit_internal_error();
            }

            int id = ++g_while_label_counter;

            codegen_while_start(id);

            const char *cond = codegen_arithmetic_expression(s->condition, frame);

            codegen_while_condition(frame, cond, id);

            free((void *) cond);

            for (ListNode *n = s->statements->first; n; n = n->next) {
                codegen_statement((StatementPtr) n->data, frame);
            }

            codegen_while_end(id);
            break;
        }
        case ST_LOOP_FOR: { break; }

        case ST_RETURN: {
            ReturnStatementPtr s = (ReturnStatementPtr) statement->data;
            if (!s) {
                exit_internal_error();
            }

            g_function_has_return = 1;

            if (s->value) {
                const char *value = codegen_arithmetic_expression(s->value, frame);
                codegen_emit("MOVE LF@%%retval1 %s\n", value);

                free((void *) value);
            }

            codegen_emit("POPFRAME\n");
            codegen_emit("RETURN\n");
            break;
        }
        case ST_BLOCK: {
            ListPtr statements = (ListPtr) statement->data;

            if (statements != NULL) {
                for (ListNode *n = statements->first; n; n = n->next) {
                    codegen_statement((StatementPtr) n->data, frame);
                }
            }
            break;
        }
    }
}

void codegen_functions(ParserPtr parser) {
    list_first(parser->ast->functions);
    while (list_is_active(parser->ast->functions)) {
        if (strcmp(((FunctionPtr) (list_get_data(parser->ast->functions)))->name, "main") == 0 && ((
                FunctionPtr) (list_get_data(parser->ast->functions)))->params->count == 0) {
            list_next(parser->ast->functions);
            continue;
        }

        g_pass_mode = 0;
        codegen_function_start(((FunctionPtr) (list_get_data(parser->ast->functions)))->name);

        int idx = 1;
        list_first(((FunctionPtr) (list_get_data(parser->ast->functions)))->params);
        while (list_is_active(((FunctionPtr) (list_get_data(parser->ast->functions)))->params)) {
            char *dst = ((TokenPtr) list_get_data(((FunctionPtr) (list_get_data(parser->ast->functions)))->params))->
                    Data.str_value;
            codegen_emit("DEFVAR LF@%s\n", dst);
            char *src = name_scope(parser, "LF@%", idx);
            codegen_emit("MOVE LF@%s %s\n", dst, src);
            free(src);

            list_next(((FunctionPtr) (list_get_data(parser->ast->functions)))->params);
            idx++;
        }

        g_pass_mode = 1;
        g_variable_counter = 0;
        for (ListNode *n = ((FunctionPtr) (list_get_data(parser->ast->functions)))->body->first; n; n = n->next) {
            codegen_statement((StatementPtr) n->data, LOCAL_FRAME);
        }

        g_pass_mode = 2;
        codegen_reset_counters();

        for (ListNode *n = ((FunctionPtr) (list_get_data(parser->ast->functions)))->body->first; n; n = n->next) {
            StatementPtr stmt = (StatementPtr) n->data;
            codegen_statement(stmt, LOCAL_FRAME);
        }

        g_pass_mode = 0;
        codegen_function_end(((FunctionPtr) (list_get_data(parser->ast->functions)))->name);

        list_next(parser->ast->functions);
    }
}

void codegen_program(ParserPtr parser) {
    if (!parser) {
        exit_internal_error();
    }

    g_pass_mode = 0;
    codegen_header();

    codegen_strcmp();
    codegen_substring();

    codegen_functions(parser);

    g_pass_mode = 0;
    codegen_function_start("main");

    for (size_t i = 0; i < parser->ast->global_variables->arr_size; i++) {
        if (parser->ast->global_variables->items[i] == nullptr) continue;

        char *global = parser->ast->global_variables->items[i]->key;

        codegen_emit("DEFVAR GF@%s\n", global);
    }

    g_pass_mode = 1;
    g_variable_counter = 0;
    for (ListNode *n = parser->ast->main_function->body->first; n; n = n->next) {
        codegen_statement((StatementPtr) n->data, LOCAL_FRAME);
    }

    g_pass_mode = 2;
    codegen_reset_counters();

    for (ListNode *n = parser->ast->main_function->body->first; n; n = n->next) {
        StatementPtr stmt = (StatementPtr) n->data;
        codegen_statement(stmt, LOCAL_FRAME);
    }

    g_pass_mode = 0;
    codegen_function_end("main");
}
