#include <stdio.h>

#include "codegenerator.h"
#include "scanner.h"
#include "parser/parser.h"

int main(void) {
    scanner_init(stdin);
    ListPtr tokens = tokens_to_list();
    ParserPtr parser = init_parser(tokens);
    int result = parse_program(parser);
    if (result != 0) exit(result);
    codegen_program(parser);
    parser_destroy(parser);
    return 0;
}
