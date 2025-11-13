#include <stdio.h>
#include <stdlib.h>
#include "ast.h"
extern int yyparse();
extern FILE* yyin;
extern ProgramNode* ast_root;

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <input_file>\n", argv[0]);
        return 1;
    }
    yyin = fopen(argv[1], "r");
    if (!yyin) {
        perror("Failed to open input file");
        return 1;
    }
    ast_root = create_program();
    if (!ast_root) {
        fprintf(stderr, "Failed to create program node\n");
        fclose(yyin);
        return 1;
    }

    if (yyparse() != 0) {
        fprintf(stderr, "Parsing failed\n");
        free_ast(ast_root);
        fclose(yyin);
        return 1;
    }

    fclose(yyin);

    char* json_output = ast_to_json(ast_root);
    if (json_output) {
        printf("%s\n", json_output);
        free(json_output);
    } else {
        fprintf(stderr, "Failed to generate JSON output\n");
    }

    free_ast(ast_root);

    return 0;
}
