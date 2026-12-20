%option noyywrap
%%
[0-9]+		{ printf("NUM(%s)", yytext); }
[a-z]+		{ printf("WORD(%s)", yytext); }
.|\n		{ ECHO; }
%%
int main(void) { yylex(); return 0; }
