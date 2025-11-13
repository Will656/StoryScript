%{
    #include "parser.tab.h" 
    #include <string.h>
    #include <stdio.h>
    extern int yylineno; 
    extern void yyerror(const char *);
%}

%option noyywrap 

%%
"SCENE"          { return SCENE; }
"text"           { return TEXT; }
"choice"         { return CHOICE; }
"->"             { return ARROW; }
"{"              { return LBRACE; }
"}"              { return RBRACE; }

[a-zA-Z_][a-zA-Z_0-9]* { yylval.str = strdup(yytext); return IDENTIFIER; }

\"[^"]*\"        { yytext[yyleng-1] = '\0'; 
                  yylval.str = strdup(yytext+1); 
                  return STRING;
                 }

[\t\r\n ]+       ; 
.                {
                 char msg[50];
                 snprintf(msg, sizeof(msg), "Invalid character '%s' at line %d", yytext, yylineno);
                 yyerror(msg);
                 }

%%
/*
int main() {
    int token;
    while ((token = yylex()) != 0) {
        printf("Token: %d, Value: %s\n", token, yytext);
    }
    return 0;
}
*/