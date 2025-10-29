//
// Created by filipv on 26.10.25.
//

#ifndef IFJ25_COMPILER_ERROR_CODES_H
#define IFJ25_COMPILER_ERROR_CODES_H

/* --- SUCCESS --- */

#define OPERATION_OK                            0

/* --- COMPILE-TIME ERRORS --- */

#define LEXICAL_ERROR                           1
#define SYNTAX_ERROR                            2
#define SEMANTIC_UNDEFINED_ERROR                3
#define SEMANTIC_REDEFINITION_ERROR             4
#define SEMANTIC_PARAM_ERROR                    5
#define SEMANTIC_TYPE_ERROR                     6
#define SEMANTIC_OTHER_ERROR                    10

#define INTERNAL_ERROR                          99

/* --- RUNTIME ERRORS --- */

#define RUNTIME_SEMANTIC_BUILDIN_TYPE_ERROR     25
#define RUNTIME_SEMANTIC_TYPE_ERROR             26
#define RUNTIME_WRONG_INPUT_PARAM               50
#define RUNTIME_ANALYSIS_ERROR                  51
#define RUNTIME_SEMANTIC_ERROR                  52
#define RUNTIME_WRONG_TYPE_OPERANDS             53
#define RUNTIME_UNDEFINED_VARIABLE              54
#define RUNTIME_FRAME_NOT_FOUNT                 55
#define RUNTIME_MISSING_VALUE                   56
#define RUNTIME_WRONG_VALUE_OPERAND             57
#define RUNTIME_STRING_ERROR                    58
#define RUNTIME_INTERNAL_ERROR                  60

#endif //IFJ25_COMPILER_ERROR_CODES_H