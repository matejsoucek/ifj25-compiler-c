//
// Created by filipv on 26.10.25.
//

#ifndef IFJ25_COMPILER_PRECEDENCE_ANALYSIS_H
#define IFJ25_COMPILER_PRECEDENCE_ANALYSIS_H
#include "parser.h"

/* --- Precedence table --- */

typedef enum TableRelations {
    TR_OPEN,  // <
    TR_CLOSE, // >
    TR_EQUAL, // =
    TR_EMPTY, // x
    TR_ACCEPT, // $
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

int reduce_expression(Parser *parser);

ExpressionTreePtr parse_expression(Parser *parser);

#endif //IFJ25_COMPILER_PRECEDENCE_ANALYSIS_H