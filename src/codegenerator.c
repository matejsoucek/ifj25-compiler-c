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
    printf("# --- Built-in functions ---\n");
    //TODO

    printf("# --- Global definitions ---\n");
    //TODO
}

void codegen_start(void) {
    printf("LABEL main\n");
    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");
}

void codegen_end(void) {
    printf("POPFRAME\n");
    printf("EXIT int@0\n");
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
