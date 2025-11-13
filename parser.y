%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h" 

void yyerror(const char *s);
int yylex();
ProgramNode* ast_root;
extern int yylineno;
%}

%union {
    char* str;
    struct ASTNode* node;
    struct SceneNode* scene;
    struct ProgramNode* program;
    struct ASTNodeArray {
        struct ASTNode** nodes;
        int count;
    } node_array;
}

%token SCENE TEXT CHOICE ARROW LBRACE RBRACE
%token <str> STRING IDENTIFIER

%type <program> program
%type <scene> scene
%type <node> statement
%type <node_array> statements 
%type <node_array> non_empty_statements // New non-terminal for non-empty lists

%%

program:
    sections
    {
        $$ = ast_root; // Assuming ast_root is populated by add_scene calls
    }
    ;

sections:
    sections section
    |
    section
    ;

section:
    scene
    {
        if (ast_root == NULL) {
            ast_root = create_program(); 
        }
        add_scene(ast_root, $1);
    }
    ;

scene:
    SCENE IDENTIFIER LBRACE statements RBRACE
    {
        $$ = create_scene($2, $4.nodes, $4.count);
        free($2);
    }
    ;

// Resolved shift/reduce conflict by separating empty and non-empty lists
statements:
    /* empty */
    {
        // For an empty list, return a struct indicating no nodes and count 0
        $$ = (struct ASTNodeArray){ .nodes = NULL, .count = 0 };
    }
    |
    non_empty_statements
    {
        $$ = $1; // Pass the list from non_empty_statements
    }
    ;

non_empty_statements:
    statement
    {
        // First statement: allocate for one node
        $$ = (struct ASTNodeArray){ .nodes = malloc(sizeof(ASTNode*)), .count = 1 };
        if ($$.nodes == NULL) {
            fprintf(stderr, "Memory allocation failed for statements.\n");
            exit(1);
        }
        $$.nodes[0] = $1;
    }
    |
    non_empty_statements statement
    {
        // Append subsequent statements: reallocate and add
        int new_count = $1.count + 1;
        $$ = (struct ASTNodeArray){ .nodes = realloc($1.nodes, sizeof(ASTNode*) * new_count), .count = new_count };
        if ($$.nodes == NULL) {
            fprintf(stderr, "Memory reallocation failed for statements.\n");
            exit(1);
        }
        $$.nodes[new_count - 1] = $2;
    }
    ;

statement:
    TEXT STRING
    {
        $$ = (ASTNode*)create_text($2);
        free($2); // Free the string allocated by strdup in lexer
    }
    |
    CHOICE STRING ARROW IDENTIFIER
    {
        $$ = (ASTNode*)create_choice($2, $4);
        free($2); // Free the string allocated by strdup in lexer
        free($4); // Free the identifier string allocated by strdup in lexer
    }
    ;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Syntax Error: %s at line %d\n", s, yylineno);
}

// You'll likely need a main function in a separate .c file or here for testing
// Example:
/*
int main() {
    ast_root = create_program(); // Initialize your global AST root
    yyparse();
    if (ast_root) {
        // You can now traverse or process ast_root
        // Remember to free ast_root and all its children at the end of program execution
    }
    return 0;
}
*/