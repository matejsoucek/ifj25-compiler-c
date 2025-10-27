//
// Created by matejsoucek on 10/21/25.
//

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "codegenerator.h"

#include <ctype.h>


void codegen_header(void) {
    printf(".IFJcode25\n");
    printf("# ===== Program start =====\n");
    //TODO
    printf("JUMP $$main\n\n");
    printf("# --- Global definitions ---\n");
    //TODO
}


void codegen_function_start(const char *func_name) {

    if (strcmp(func_name, "main") == 0) {
        printf("LABEL $$%s\n", func_name);
        printf("CREATEFRAME\n");    // main -> no frame
        printf("PUSHFRAME\n");
        // Main has no return value
    } else {
        // Common user functions
        printf("LABEL $%s\n", func_name);
        printf("PUSHFRAME\n");
        printf("DEFVAR LF@%%retval1\n");
        printf("MOVE LF@%%retval1 nil@nil\n");
    }

}

void codegen_function_end(const char *func_name) {

    if (strcmp(func_name, "main") == 0) {
        // Main ends with EXIT
        printf("POPFRAME\n");
        printf("EXIT int@0\n\n");
    } else {
        // Other functions ends with RETURN
        printf("POPFRAME\n");
        printf("RETURN\n\n");
    }
}

void codegen_function_call(const char *func_name, const char *result_dst_var, const char **args, int arg_count) {

    // create a new TF for passing parameters
    printf("CREATEFRAME\n");

    for (int i = 0; i < arg_count; i++) {
        // Define a new variable TF@%<i+1> for each argument
        printf("DEFVAR TF@%%%d\n", i + 1);

        char formatted[256];    //Helper variable to store formatted argument
        // Arguments from calling function are usually LF
        //Arguments are formatted by our helper function codegen_format_operand_raw()
        codegen_format_operand_raw(LOCAL_FRAME, args[i], formatted);

        // Assign the formatted value into the corresponding TF variable
        printf("MOVE TF@%%%d %s\n", i + 1, formatted);
    }

    printf("CALL $%s\n", func_name);

    if (result_dst_var != NULL) {
        // If the caller expects a return value, move it from TF@%retval1
        // into the destination variable inside the callers local frame.
        printf("MOVE LF@%s TF@%%retval1\n", result_dst_var);
    }
}


void codegen_defvar(FRAME_TYPE frame, char* name) {
    switch (frame) {
        case LOCAL_FRAME:
            printf("DEFVAR LF@%s\n", name);
            break;
        case TEMPORARY_FRAME:
            printf("DEFVAR TF@%s\n", name);
            break;
        case GLOBAL_FRAME:
            printf("DEFVAR GF@%s\n", name);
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

    printf("MOVE %s%s %s\n", frame_prefix(frame), dst, op);
}

void codegen_write(FRAME_TYPE frame, const char *src) {
    char op[256];
    if (!codegen_format_operand_print(frame, src, op)) return;

    printf("WRITE %s\n", op);
}
