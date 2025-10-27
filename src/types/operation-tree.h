//
// Created by filipv on 27.10.25.
//

#ifndef IFJ25_COMPILER_OPERATION_TREE_H
#define IFJ25_COMPILER_OPERATION_TREE_H

typedef enum {
    ST_ASSIGN,
    ST_LOOP_WHILE,
    ST_COND_IFELSE,
    ST_COND_IF,
} StatementType;

typedef struct {
    StatementType type;
} StatementNode;

#endif //IFJ25_COMPILER_OPERATION_TREE_H