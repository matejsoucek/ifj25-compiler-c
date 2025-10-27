//
// Created by filipv on 26.10.25.
//

#ifndef IFJ25_COMPILER_PRECEDENCE_ANALYSIS_H
#define IFJ25_COMPILER_PRECEDENCE_ANALYSIS_H

/* --- Precedence table --- */

typedef enum TableRelations {
    TR_OPEN,
    TR_CLOSE,
    TR_EQUAL,
    TR_EMPTY,
} TableRelations;

extern TableRelations precedence_table[15][15];

/* --- Function Prototypes --- */

int reduce_expression();

int parse_expression();

#endif //IFJ25_COMPILER_PRECEDENCE_ANALYSIS_H