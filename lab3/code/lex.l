%{
#include <stdio.h>
#include <string.h>

#define KW_NUM 8
#define SYM_NUM 28
#define MAX_LEN 256

int symkind(const char*);

int line_cursor = 1;
int row_cursor = 1;

const char* keywords[KW_NUM] = {
    "int",
    "void",
    "return",
    "const",
    "main",
    "float",
    "if",
    "else"
};

const char* symtable[SYM_NUM] = {
    "int", "void", "return", "const", "main", "float", "if", "else",
    "+", "-", "*", "/", "%", "=", ">", "<", "==", "<=", ">=", "!=", "&&", "||",
    "(", ")", "{", "}", ";", ","
};
%}

%%

[a-zA-Z]+        {
    row_cursor += yyleng;
    char lc[MAX_LEN];
    strcpy(lc, yytext);
    strlwr(lc);
    int i;
    for (i=0; i<KW_NUM; ++i) {
        if (strcmp(lc, keywords[i])==0) break;
    }
    if (i==KW_NUM) printf("%s\t<IDN,%s>\n", yytext, yytext);
    else printf("%s\t<KW,%d>\n",  yytext, symkind(lc));
}

"+"|"-"|"*"|"/"|"%"|"="|">"|"<"|"=="|"<="|">="|"!="|"&&"|"||"   {
    row_cursor += yyleng;
    printf("%s\t<OP,%d>\n",  yytext, symkind(yytext));
}

"("|")"|"{"|"}"|";"|"," {
    row_cursor += yyleng;
    printf("%s\t<SE,%d>\n",  yytext, symkind(yytext));
}

[_a-zA-Z][a-zA-Z_0-9]*  {
    row_cursor += yyleng;
    printf("%s\t<IDN,%s>\n", yytext, yytext);
}

"0"|[1-9][0-9]* {
    row_cursor += yyleng;
    printf("%s\t<INT,%s>\n", yytext, yytext);
}

([0-9]|[1-9][0-9]*)\.[0-9]+ {
    row_cursor += yyleng;
    printf("%s\t<FLOAT,%s>\n", yytext, yytext);
}

[ \t]   {
    row_cursor += 1;
}

[\n]    {
    line_cursor++;
    row_cursor = 1;
}

.   {
    printf("%s\t<ERROR,%d,%d>\n", yytext, line_cursor, row_cursor);
    row_cursor += yyleng;
}

%%

int yywrap(void) {
    return 1;
}

int get_sym_id(const char* yytext) {
    int i;
    for (i=0; i<SYM_NUM; ++i) {
        if (strcmp(yytext, symtable[i])==0) return i+1;
    }
    return 0;
}

int main(void) {
    yylex();
    return 0;
}
