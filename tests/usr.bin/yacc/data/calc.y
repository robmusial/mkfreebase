%{
#include <stdio.h>
int yylex(void);
void yyerror(const char *);
%}
%token NUM
%left '+' '-'
%left '*' '/'
%%
expr: expr '+' expr | expr '-' expr | expr '*' expr | expr '/' expr
    | '(' expr ')' | NUM ;
%%
