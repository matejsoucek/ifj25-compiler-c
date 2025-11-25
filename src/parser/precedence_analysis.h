//
// Created by filipv on 26.10.25.
//

#ifndef IFJ25_COMPILER_PRECEDENCE_ANALYSIS_H
#define IFJ25_COMPILER_PRECEDENCE_ANALYSIS_H
#include "parser.h"

/* --- parsing config --- */

extern bool g_perform_expression_optimizations; // for this to work semantic checks must be enabled
extern bool g_perform_semantic_checks;
extern bool g_expression_var_defined_check;

/* --- Precedence table --- */

typedef enum {
    IDX_MUL_DIV,      // */
    IDX_PLUS_MINUS,   // +-
    IDX_REL,          // <, >, <=, >=
    IDX_IS,           // is
    IDX_EQ,           // ==, !=
    IDX_LPAREN,       // (
    IDX_RPAREN,       // )
    IDX_DOLLAR,       // $ (end of input or invalid token)
    IDX_ID,           // i (identifier, literal)
} PrecedenceTableIndex;

typedef enum TableRelations {
    TR_OPEN,   // < SHIFT
    TR_CLOSE,  // > REDUCE
    TR_EQUAL,  // =
    TR_EMPTY,  // x ERROR
    TR_ACCEPT, // $ FINISHED
} TableRelations;

/* --- Function Prototypes --- */

int check_tree_semantics(ExpressionTreePtr tree);

int reduce_expression(ListPtr stack, ParserPtr parser);

int parse_expression(Parser *parser, ExpressionTreePtr *out_tree);

#endif //IFJ25_COMPILER_PRECEDENCE_ANALYSIS_H