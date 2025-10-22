
//
// Created by matejsoucek on 10/21/25.
//

#include <stdio.h>
#include <string.h>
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

void codegen_move(FRAME_TYPE frame, const char *dst, const char *src) {
    char tmp_frame[128];    //variable used to track which frame to use(useful in printing)
    switch (frame) {    //switch-case to print MOVE and destinatoin + initialize tmp_frame
        case LOCAL_FRAME:
            printf("MOVE LF@%s ", dst);
            strcpy(tmp_frame, "LF@");
            break;
        case TEMPORARY_FRAME:
            printf("MOVE TF@%s ", dst);
            strcpy(tmp_frame, "TF@");
            break;
        case GLOBAL_FRAME:
            printf("MOVE GF@%s ", dst);
            strcpy(tmp_frame, "GF@");
            break;
    }

    if (is_literal_digit(src)) {    //if the source is digit
        if (strchr(src, '.') != NULL) { //check if it includes dot (than it is float)
            printf("float@%s\n", src);
        }
        else {
            printf("int@%s\n", src);    //else it is an integer
        }
    }
    else if (strcmp(src, "true") == 0 || strcmp(src, "false") == 0) {   //if the source is true or false, then it is boolean
        printf("bool@%s\n", src);
    }
    else if (strcmp(src, "nil") == 0) { //if the source is nil
        printf("nil@%s\n", src);
    }
    //TODO
    //VYRESIT STRING S OSTATNIMA
    else if (src[0] == '"') {   //if the source starts with '"', then it is string
        size_t len = strlen(src);
        char tmp[256];

        // copy string without ""
        strncpy(tmp, src + 1, len - 2);
        tmp[len - 2] = '\0';

        printf("string@%s\n", tmp);
        return;
    }

    else {  //else it is variable
        printf("%s%s\n", tmp_frame, src);
    }

}

