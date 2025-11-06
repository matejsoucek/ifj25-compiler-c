//
// Created by matejsoucek on 10/21/25.
//

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "codegenerator.h"
#include <ctype.h>
#include <stdarg.h>
#include "list.h"
#include "expression-tree.h"

static int tmp_counter = 0;
static int codegen_new_tmp_id() {
    return ++tmp_counter;
}


static ListPtr codegen_output_list = NULL;

void codegen_set_output_list(ListPtr list) {
    codegen_output_list = list;
}

void codegen_emit(const char *fmt, ...) {
    char buffer[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);
    if (codegen_output_list != NULL) {
        char *copy = strdup(buffer);
        if (!copy) return;
        list_append(codegen_output_list, copy);
    } else {
        fputs(buffer, stdout);
    }
}




void codegen_header(void) {
    codegen_emit(".IFJcode25\n");
    codegen_emit("# ===== Program start =====\n");
    //TODO
    codegen_emit("JUMP $$main\n\n");
    codegen_emit("# --- Global definitions ---\n");
    //TODO
}


void codegen_function_start(const char *func_name) {

    if (strcmp(func_name, "main") == 0) {
        codegen_emit("LABEL $$%s\n", func_name);
        codegen_emit("CREATEFRAME\n");    // main -> no frame
        codegen_emit("PUSHFRAME\n");
        // Main has no return value
    } else {
        // Common user functions
        codegen_emit("LABEL $%s\n", func_name);
        codegen_emit("PUSHFRAME\n");
        codegen_emit("DEFVAR LF@%%retval1\n");
        codegen_emit("MOVE LF@%%retval1 nil@nil\n");
    }

}

void codegen_function_end(const char *func_name) {

    if (strcmp(func_name, "main") == 0) {
        // Main ends with EXIT
        codegen_emit("POPFRAME\n");
        codegen_emit("EXIT int@0\n\n");
    } else {
        // Other functions ends with RETURN
        codegen_emit("POPFRAME\n");
        codegen_emit("RETURN\n\n");
    }
}

void codegen_function_call(const char *func_name, const char *result_dst_var, const char **args, int arg_count) {

    // create a new TF for passing parameters
    codegen_emit("CREATEFRAME\n");

    for (int i = 0; i < arg_count; i++) {
        // Define a new variable TF@%<i+1> for each argument
        codegen_emit("DEFVAR TF@%%%d\n", i + 1);

        char formatted[256];    //Helper variable to store formatted argument
        // Arguments from calling function are usually LF
        //Arguments are formatted by our helper function codegen_format_operand_raw()
        codegen_format_operand_raw(LOCAL_FRAME, args[i], formatted);

        // Assign the formatted value into the corresponding TF variable
        codegen_emit("MOVE TF@%%%d %s\n", i + 1, formatted);
    }

    codegen_emit("CALL $%s\n", func_name);

    if (result_dst_var != NULL) {
        // If the caller expects a return value, move it from TF@%retval1
        // into the destination variable inside the callers local frame.
        codegen_emit("MOVE LF@%s TF@%%retval1\n", result_dst_var);
    }
}


void codegen_defvar(FRAME_TYPE frame, char* name) {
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

    int dot_cnt = 0;    //variable used for counting '.' (no more dots than one in number)
    if (*s == '+' || *s == '-') s++;    //in case number is negative

    if (!isdigit(*s)) return 0; //first character must be number (except '-' above)

    while (*s) { //looping through every character
        if (isdigit(*s)) {  //if character is digit, move to next
            s++;
            continue;
        }
        if (*s == '.' && dot_cnt == 0) {    //if the character is dot, make sure it is the only one dot in *s
            dot_cnt = 1;
            s++;
            continue;
        }
        return 0;   //everything else is invalid
    }
    return 1;
}

static const char *frame_prefix(FRAME_TYPE f) {
    switch (f) {
        case LOCAL_FRAME:     return "LF@";
        case TEMPORARY_FRAME: return "TF@";
        case GLOBAL_FRAME:    return "GF@";
    }
    return ""; // it should never happen
}

int codegen_format_operand_raw(FRAME_TYPE frame, const char *src, char *out) {

    if (is_literal_digit(src)) {    //if the source is digit
        if (strchr(src, '.') != NULL) { //check if it includes dot (than it is float)
            sprintf(out, "float@%s", src);
        }
        else {
            sprintf(out, "int@%s", src);
        }
        return 1;
    }
    else if (strcmp(src, "true") == 0 || strcmp(src, "false") == 0) {   //if the source is true or false, then it is boolean
        sprintf(out, "bool@%s", src);
        return 1;
    }
    else if (strcmp(src, "nil") == 0) { //if the source is nil
        sprintf(out, "nil@nil");
        return 1;
    }
    //TODO
    //VYRESIT STRING S OSTATNIMA
    else if (src[0] == '"') {   //if the source starts with '"', then it is string
        size_t len = strlen(src);
        if (len >= 2) {
            // delete ""
            sprintf(out, "string@%.*s", (int)(len - 2), src + 1);
            return 1;
        }
        return 0;
    }

    sprintf(out, "%s%s", frame_prefix(frame), src);
    return 1;
}

int codegen_format_operand_print(FRAME_TYPE frame, const char *src, char *out) {

    if (is_literal_digit(src)) {    //if the source is digit
        if (strchr(src, '.') != NULL) { //check if it includes dot (than it is float)
            double d = strtod(src, NULL);
            sprintf(out, "float@%a", d);
        }
        else {
            int i = atoi(src);
            sprintf(out, "int@%d", i);
        }
        return 1;
    }
    else if (strcmp(src, "true") == 0 || strcmp(src, "false") == 0) {   //if the source is true or false, then it is boolean
        sprintf(out, "bool@%s", src);
        return 1;
    }
    else if (strcmp(src, "nil") == 0) { //if the source is nil
        sprintf(out, "nil@nil");
        return 1;
    }
    //TODO
    //VYRESIT STRING S OSTATNIMA
    else if (src[0] == '"') {   //if the source starts with '"', then it is string
        size_t len = strlen(src);
        if (len >= 2) {
            // delete ""
            sprintf(out, "string@%.*s", (int)(len - 2), src + 1);
            return 1;
        }
        return 0;
    }

    sprintf(out, "%s%s", frame_prefix(frame), src);
    return 1;
}

void codegen_move(FRAME_TYPE frame, const char *dst, const char *src) {
    char op[256];
    if (!codegen_format_operand_raw(frame, src, op)) return;

    codegen_emit("MOVE %s%s %s\n", frame_prefix(frame), dst, op);
}

void codegen_write(FRAME_TYPE frame, const char *src) {
    char op[256];
    if (!codegen_format_operand_print(frame, src, op)) return;

    codegen_emit("WRITE %s\n", op);
}

void codegen_read(FRAME_TYPE frame, const char *dst,const char *var_type) {
    codegen_emit("READ %s%s %s\n", frame_prefix(frame), dst, var_type);
    //TODO kontrola var_type???
}

void codegen_binoperations(const char* operator, FRAME_TYPE frame, const char *dst, const char *x, const char *y) {
    char op1[256];
    char op2[256];
    codegen_format_operand_raw(frame, x, op1);
    codegen_format_operand_raw(frame, y, op2);
    codegen_emit("%s %s%s %s %s\n", operator, frame_prefix(frame), dst, op1, op2);
}
void codegen_unoperations(const char* operator, FRAME_TYPE frame, const char *dst, const char *x) {
    char op1[256];
    codegen_format_operand_raw(frame, x, op1);
    codegen_emit("%s %s%s %s\n", operator, frame_prefix(frame), dst, op1);
}

void codegen_add(FRAME_TYPE frame, const char *dst, const char *x, const char *y) {
    int label_id = codegen_new_tmp_id();

    char left_type[64], right_type[64];
    char is_str_left[64], is_str_right[64];
    char both_str[64];

    sprintf(left_type, "__typeL%d", codegen_new_tmp_id());
    sprintf(right_type, "__typeR%d", codegen_new_tmp_id());
    sprintf(is_str_left, "__isStrL%d", codegen_new_tmp_id());
    sprintf(is_str_right, "__isStrR%d", codegen_new_tmp_id());
    sprintf(both_str, "__bothStr%d", codegen_new_tmp_id());

    codegen_defvar(frame, left_type);
    codegen_defvar(frame, right_type);
    codegen_defvar(frame, is_str_left);
    codegen_defvar(frame, is_str_right);
    codegen_defvar(frame, both_str);

    codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), left_type, x);
    codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), right_type, y);

    codegen_emit("EQ %s%s %s string@string\n", frame_prefix(frame), is_str_left, frame_prefix(frame), left_type);
    codegen_emit("EQ %s%s %s string@string\n", frame_prefix(frame), is_str_right, frame_prefix(frame), right_type);
    codegen_and(frame, both_str, is_str_left, is_str_right);

    codegen_emit("JUMPIFNEQ $add_num_%d %s%s bool@true\n", label_id, frame_prefix(frame), both_str);

    codegen_concat(frame, dst, x, y);
    codegen_emit("JUMP $add_end_%d\n", label_id);

    codegen_emit("LABEL $add_num_%d\n", label_id);
    codegen_binoperations("ADD", frame, dst, x, y);

    codegen_emit("LABEL $add_end_%d\n", label_id);
}
void codegen_sub(FRAME_TYPE frame, const char *dst, const char *x, const char *y) {
    codegen_binoperations("SUB", frame, dst, x, y);
}
void codegen_mul(FRAME_TYPE frame, const char *dst, const char *x, const char *y) {
    codegen_binoperations("MUL", frame, dst, x, y);
}
void codegen_div(FRAME_TYPE frame, const char *dst, const char *x, const char *y) {
    codegen_binoperations("DIV", frame, dst, x, y);
}
void codegen_idiv(FRAME_TYPE frame, const char *dst, const char *x, const char *y) {
    codegen_binoperations("IDIV", frame, dst, x, y);
}
void codegen_eq(FRAME_TYPE frame, const char *dst, const char *x, const char *y) {
    codegen_binoperations("EQ", frame, dst, x, y);
}
void codegen_gt(FRAME_TYPE frame, const char *dst, const char *x, const char *y) {
    codegen_binoperations("GT", frame, dst, x, y);
}
void codegen_lt(FRAME_TYPE frame, const char *dst, const char *x, const char *y) {
    codegen_binoperations("LT", frame, dst, x, y);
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
    //TODO nevyresene retezce jeste z raw funkce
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

//TODO, zatim muzu while condition takhle nechat pozdeji v hlavni funkci pri volani while
//si vyctu podminku while cyklu kterou kdyztak printnu pred tim, stejna logika jako u if
void codegen_while_condition(FRAME_TYPE frame, const char* condition, int label_id) {
    char op1[128];
    codegen_format_operand_raw(frame, condition, op1);
    codegen_emit("JUMPIFEQ $while_end_%d %s bool@false\n", label_id, op1);
}


void codegen_while_end(int label_id) {
    codegen_emit("JUMP $while_start_%d\n", label_id);
    codegen_emit("LABEL $while_end_%d\n", label_id);
}


//TODO, z hlavni funkce se zavola pomocna funkce na podminku,ktera vytiskne napriklad...
//LT LF@tmp1 LF@a LF@b
//EQ LF@tmp2 LF@c int@0
//AND LF@cond LF@tmp1 LF@tmp2
//codegen_if uz pracuje jen s LF@cond
void codegen_if(FRAME_TYPE frame, const char* condition, int label_id) {
    char op1[128];
    codegen_format_operand_raw(frame, condition, op1);
    codegen_emit("JUMPIFEQ $else_%d %s bool@false\n", label_id, op1);
}

void codegen_else(int label_id) {
    codegen_emit("JUMP $ifend_%d\n", label_id);
    codegen_emit("LABEL $else_%d\n", label_id);
}

void codegen_if_end(int label_id) {
    codegen_emit("LABEL $ifend_%d\n", label_id);
}


const char* codegen_arithmetic_expression(ExpressionTreePtr expression, FRAME_TYPE frame, char* result_name) {
    if (expression == NULL) {
        return "nil@nil";
    }

    sprintf(result_name, "__tmp%d", codegen_new_tmp_id());
    codegen_defvar(frame, result_name);

     switch (expression->type) {

        case NUMBER: {
            char lit_buf[64];
            sprintf(lit_buf, "%g", expression->data.num_value);
            char formatted[128];
            codegen_format_operand_raw(frame, lit_buf, formatted);
            codegen_move(frame, result_name, formatted);
            break;
        }

        case STRING: {
            char formatted[256];
            codegen_format_operand_raw(frame, expression->data.str_value, formatted);
            codegen_move(frame, result_name, formatted);
            break;
        }

        case BOOLEAN: {
            char formatted[64];
            codegen_format_operand_raw(frame,
                                       expression->data.bool_value ? "true" : "false",
                                       formatted);
            codegen_move(frame, result_name, formatted);
            break;
        }

        case NULL_VALUE: {
            char formatted[64];
            codegen_format_operand_raw(frame, "nil", formatted);
            codegen_move(frame, result_name, formatted);
            break;
        }

        case VARIABLE: {
            char formatted[128];
            codegen_format_operand_raw(frame, expression->data.var_name, formatted);
            codegen_move(frame, result_name, formatted);
            break;
        }

         case TYPE:
             break;
         case FUNCALL:
             break;

        case OPERATOR: {
            char left_tmp[64], right_tmp[64];
            const char *left = codegen_arithmetic_expression(expression->left, frame, left_tmp);
            const char *right = codegen_arithmetic_expression(expression->right, frame, right_tmp);

            switch (expression->data.operator_type) {

                case OT_PLUS:
                    codegen_add(frame, result_name, left, right);
                    break;
                case OT_MINUS:
                    codegen_sub(frame, result_name, left, right);
                    break;
                case OT_MULTIPLY:
                    codegen_mul(frame, result_name, left, right);
                    break;
                case OT_DIVIDE:
                    codegen_div(frame, result_name, left, right);
                    break;
                case OT_EQUAL:
                    codegen_eq(frame, result_name, left, right);
                    break;
                case OT_NOT_EQUAL:
                    codegen_eq(frame, result_name, left, right);
                    codegen_not(frame, result_name, result_name);
                    break;
                case OT_LESS:
                    codegen_lt(frame, result_name, left, right);
                    break;
                case OT_GREATER:
                    codegen_gt(frame, result_name, left, right);
                    break;
                case OT_LESS_EQUAL:
                    // a <= b → NOT(a > b)
                    codegen_gt(frame, result_name, left, right);
                    codegen_not(frame, result_name, result_name);
                    break;
                case OT_GREATER_EQUAL:
                    // a >= b → NOT(a < b)
                    codegen_lt(frame, result_name, left, right);
                    codegen_not(frame, result_name, result_name);
                    break;

                case OT_IS:
                    char type_var[64];
                    sprintf(type_var, "__type%d", ++tmp_counter);
                    codegen_defvar(frame, type_var);
                    codegen_emit("TYPE %s%s %s\n", frame_prefix(frame), type_var, left);

                    codegen_eq(frame, result_name, frame_prefix(frame), type_var);
                    break;
                case OT_ASSIGN:
                    break;
                case OT_PLUS_ASSIGN:
                    break;
                case OT_MINUS_ASSIGN:
                    break;

            }
            break;
        }

    }
    static char full_name[64];
    sprintf(full_name, "%s%s", frame_prefix(frame), result_name);
    return full_name;
}