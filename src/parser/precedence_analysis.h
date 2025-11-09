//
// Created by filipv on 26.10.25.
//

#ifndef IFJ25_COMPILER_PRECEDENCE_ANALYSIS_H
#define IFJ25_COMPILER_PRECEDENCE_ANALYSIS_H
#include "parser.h"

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

const TableRelations PRECEDENCE_TABLE[9][9] = {
//    */         +-        REL       IS        EQ        (         )         $         i
{TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_OPEN,  TR_CLOSE, TR_CLOSE,  TR_OPEN},  // */
{TR_OPEN,  TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_OPEN,  TR_CLOSE, TR_CLOSE,  TR_OPEN},  // +-
{TR_OPEN,  TR_OPEN,  TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_OPEN,  TR_CLOSE, TR_CLOSE,  TR_OPEN},  // REL
{TR_OPEN,  TR_OPEN,  TR_OPEN,  TR_CLOSE, TR_CLOSE, TR_OPEN,  TR_CLOSE, TR_CLOSE,  TR_OPEN},  // IS
{TR_OPEN,  TR_OPEN,  TR_OPEN,  TR_OPEN,  TR_CLOSE, TR_OPEN,  TR_CLOSE, TR_CLOSE,  TR_OPEN},  // EQ
{TR_OPEN,  TR_OPEN,  TR_OPEN,  TR_OPEN,  TR_OPEN,  TR_OPEN,  TR_EQUAL, TR_EMPTY,  TR_OPEN},  // (
{TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_EMPTY, TR_CLOSE, TR_CLOSE,  TR_EMPTY}, // )
{TR_OPEN,  TR_OPEN,  TR_OPEN,  TR_OPEN,  TR_OPEN,  TR_OPEN,  TR_EMPTY, TR_ACCEPT, TR_OPEN},  // $
{TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_CLOSE, TR_EMPTY, TR_CLOSE, TR_CLOSE,  TR_EMPTY}, // i
};

/* --- Function Prototypes --- */

int reduce_expression(ListPtr stack);

ExpressionTreePtr parse_expression(Parser *parser);

#endif //IFJ25_COMPILER_PRECEDENCE_ANALYSIS_H