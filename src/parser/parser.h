/*Parser

author Oleksandr Bondar*/

#ifndef IFJ25_COMPILER_PARSER_H
#define IFJ25_COMPILER_PARSER_H
#include "types/expression-tree.h"
#include "types/list.h"
#include "symtable.h"
#include "error_codes.h"
#include "../types/token.h"
#include <stdlib.h>
#include "types/ast.h"

typedef struct parser {
    ASTPtr ast;
    ListPtr tokens;
    hash_table *global_table;
    ListPtr local_tables_list;
} Parser, *ParserPtr;

/* --- Function prototypes --- */

ParserPtr init_parser(ListPtr tokens);

int parse_program(ParserPtr parser);

void parser_destroy(ParserPtr parser);

char *name_scope(ParserPtr parser, const char *name, const int scope);

char *int_to_string(int value);

char *concat(const char *s1, const char *s2);

#endif //IFJ25_COMPILER_PARSER_H
