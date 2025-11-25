%{
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "parser.tab.h"

#define MAX_LEN 256

// Expose yyin for main
extern FILE* yyin;

// Global print helpers shared with parser
extern int action_seq;
extern char current_face_symbol[MAX_LEN];
void set_face_symbol(const char* s);
void print_move(const char* token_name);

%}
%option caseless

%%

"int"      { set_face_symbol(yytext); print_move(yytext); return KW_INT; }
"void"     { set_face_symbol(yytext); print_move(yytext); return KW_VOID; }
"return"   { set_face_symbol(yytext); print_move(yytext); return KW_RETURN; }
"const"    { set_face_symbol(yytext); print_move(yytext); return KW_CONST; }
"float"    { set_face_symbol(yytext); print_move(yytext); return KW_FLOAT; }
"if"       { set_face_symbol(yytext); print_move(yytext); return KW_IF; }
"else"     { set_face_symbol(yytext); print_move(yytext); return KW_ELSE; }

[_a-zA-Z][a-zA-Z_0-9]*  {
    set_face_symbol(yytext);
    print_move("Ident");
    yylval.str = _strdup(yytext);
    return IDENT;
}

"0"|[1-9][0-9]* {
    set_face_symbol(yytext);
    print_move("IntConst");
    yylval.ival = atoi(yytext);
    return INTCONST;
}

([0-9]|[1-9][0-9]*)\.[0-9]+ {
    set_face_symbol(yytext);
    print_move("floatConst");
    yylval.fval = atof(yytext);
    return FLOATCONST;
}

"+"    { set_face_symbol("+"); print_move("+"); return PLUS; }
"-"    { set_face_symbol("-"); print_move("-"); return MINUS; }
"*"    { set_face_symbol("*"); print_move("*"); return MUL; }
"/"    { set_face_symbol("/"); print_move("/"); return DIV; }
"%"    { set_face_symbol("%"); print_move("%"); return MOD; }
"=="   { set_face_symbol("=="); print_move("=="); return EQ; }
"!="   { set_face_symbol("!="); print_move("!="); return NEQ; }
"<="   { set_face_symbol("<="); print_move("<="); return LE; }
">="   { set_face_symbol(">="); print_move(">="); return GE; }
"<"    { set_face_symbol("<"); print_move("<"); return LT; }
">"    { set_face_symbol(">"); print_move(">"); return GT; }
"="    { set_face_symbol("="); print_move("="); return ASSIGN; }
"&&"   { set_face_symbol("&&"); print_move("&&"); return AND; }
"||"   { set_face_symbol("||"); print_move("||"); return OR; }
"!"    { set_face_symbol("!"); print_move("!"); return NOT; }

"("    { set_face_symbol("("); print_move("("); return LPAREN; }
")"    { set_face_symbol(")"); print_move(")"); return RPAREN; }
"{"    { set_face_symbol("{"); print_move("{"); return LBRACE; }
"}"    { set_face_symbol("}"); print_move("}"); return RBRACE; }
";"    { set_face_symbol(";"); print_move(";"); return SEMI; }
","    { set_face_symbol(","); print_move(","); return COMMA; }

[ \t\r]+   { /* skip */ }
[\n]        { /* skip */ }

.   {
    /* Ignore any unrecognized character to match reference behavior */
    /* Do not emit ERROR tokens */
    /* just skip */
}

%%

int yywrap(void) { return 1; }
