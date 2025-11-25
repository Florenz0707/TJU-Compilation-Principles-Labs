%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LEN 256

int yylex(void);
int yyparse(void);
void yyerror(const char* s);

// Global state for printing
int action_seq = 0;
char current_face_symbol[MAX_LEN] = "";

void set_face_symbol(const char* s) {
    strncpy(current_face_symbol, s ? s : "", MAX_LEN-1);
    current_face_symbol[MAX_LEN-1] = '\0';
}

static void print_line(const char* stack_top, const char* face, const char* act) {
    ++action_seq;
    printf("%d\t%s#%s\t%s\n", action_seq, stack_top, face, act);
}

void print_move(const char* stack_top_token_name) {
    print_line(stack_top_token_name, current_face_symbol[0] ? current_face_symbol : "", "move");
}

static void print_reduction(int rule_no, const char* lhs, const char* rhs_top_symbol_name) {
    (void)rule_no; // rule_no kept for reference; not printed per sample
    print_line(lhs, rhs_top_symbol_name, "reduction");
}

static void print_accept(void) {
    print_line("Program", "EOF", "accept");
}

%}

%union {
    int ival;
    double fval;
    char* str;
}

%token KW_INT KW_VOID KW_RETURN KW_CONST KW_FLOAT KW_IF KW_ELSE
%token IDENT INTCONST FLOATCONST
%token PLUS MINUS MUL DIV MOD ASSIGN EQ NEQ LE GE LT GT AND OR NOT
%token LPAREN RPAREN LBRACE RBRACE SEMI COMMA
%token ERROR

%nonassoc LOWER_THAN_ELSE
%nonassoc KW_ELSE

%start Program

%%

Program
    : compUnit
        { print_accept(); }
    ;

compUnit
    : compUnit compUnitItem
    | compUnitItem
    ;

/* Disambiguated top-level items (no reduce/reduce on KW_INT/KW_FLOAT) */
compUnitItem
    : constDecl
    | KW_VOID IDENT LPAREN opt_funcFParams RPAREN block
        { print_reduction(11, "funcDef", "block"); }
    | KW_INT { print_reduction(5, "bType", "int"); } typeIntAfter
    | KW_FLOAT { print_reduction(5, "bType", "float"); } typeFloatAfter
    ;

/* After seeing type KW_INT */
typeIntAfter
    : IDENT typeIntAfterIdent
    ;

typeIntAfterIdent
    : LPAREN opt_funcFParams RPAREN block
        { print_reduction(11, "funcDef", "block"); }
    | varDefTailInt varDefListInt SEMI
        { print_reduction(8, "varDecl", ";"); }
    ;

/* varDef for first identifier already consumed */
varDefTailInt
    : ASSIGN initVal
        { print_reduction(9, "varDef", "initVal"); }
    | /* empty */
        { print_reduction(9, "varDef", "Ident"); }
    ;

varDefListInt
    : /* empty */
    | COMMA IDENT varDefTailInt varDefListInt
    ;

/* After seeing type KW_FLOAT */
typeFloatAfter
    : IDENT typeFloatAfterIdent
    ;

typeFloatAfterIdent
    : LPAREN opt_funcFParams RPAREN block
        { print_reduction(11, "funcDef", "block"); }
    | varDefTailFloat varDefListFloat SEMI
        { print_reduction(8, "varDecl", ";"); }
    ;

varDefTailFloat
    : ASSIGN initVal
        { print_reduction(9, "varDef", "initVal"); }
    | /* empty */
        { print_reduction(9, "varDef", "Ident"); }
    ;

varDefListFloat
    : /* empty */
    | COMMA IDENT varDefTailFloat varDefListFloat
    ;

/* constDecl -> 'const' bType constDef (',' constDef)* ';'; */
constDecl
    : KW_CONST bType constDef opt_constdef_list SEMI
        { print_reduction(4, "constDecl", "SE_SEMICOLON"); }
    ;

opt_constdef_list
    : /* empty */
    | opt_constdef_list COMMA constDef
    ;

/* bType -> 'int' | 'float'; */
bType
    : KW_INT
        { print_reduction(5, "bType", "int"); }
    | KW_FLOAT
        { print_reduction(5, "bType", "float"); }
    ;

/* constDef -> Ident '=' constInitVal; */
constDef
    : IDENT ASSIGN constInitVal
        { print_reduction(6, "constDef", "ConstInitVal"); }
    ;

/* constInitVal -> constExp */
constInitVal
    : constExp
        { print_reduction(7, "constInitVal", "ConstExp"); }
    ;

/* Inside block declarations: decl -> constDecl | varDecl */
decl
    : constDecl
        { print_reduction(16, "decl", "constDecl"); }
    | bType varDef opt_vardef_list SEMI
        { print_reduction(8, "varDecl", ";"); print_reduction(16, "decl", "varDecl"); }
    ;

varDef
    : IDENT
        { print_reduction(9, "varDef", "Ident"); }
    | IDENT ASSIGN initVal
        { print_reduction(9, "varDef", "initVal"); }
    ;

opt_vardef_list
    : /* empty */
    | opt_vardef_list COMMA varDef
    ;

/* initVal -> exp; */
initVal
    : exp
        { print_reduction(10, "initVal", "exp"); }
    ;

/* Optional funcFParams */
opt_funcFParams
    : /* empty */
    | funcFParams
    ;

/* funcFParams -> funcFParam (',' funcFParam)*; */
funcFParams
    : funcFParam
        { print_reduction(13, "funcFParams", "funcFParam"); }
    | funcFParams COMMA funcFParam
        { print_reduction(13, "funcFParams", "funcFParam"); }
    ;

/* funcFParam -> bType Ident; */
funcFParam
    : bType IDENT
        { print_reduction(14, "funcFParam", "Ident"); }
    ;

/* block -> '{' (blockItem)* '}'; */
block
    : LBRACE opt_block_items RBRACE
        { print_reduction(15, "block", "}"); }
    ;

opt_block_items
    : /* empty */
    | opt_block_items blockItem
    ;

/* blockItem -> decl | stmt; */
blockItem
    : decl
        { print_reduction(16, "blockItem", "decl"); }
    | stmt
        { print_reduction(16, "blockItem", "stmt"); }
    ;

/* stmt using matched/unmatched to handle dangling else */
stmt
    : matched
    | unmatched
    ;

matched
    : block
        { print_reduction(17, "stmt", "block"); }
    | lVal ASSIGN exp SEMI
        { print_reduction(17, "stmt", ";"); }
    | opt_exp SEMI
        { print_reduction(17, "stmt", ";"); }
    | KW_IF LPAREN cond RPAREN matched KW_ELSE matched
        { print_reduction(17, "stmt", "if-else"); }
    | KW_RETURN opt_exp SEMI
        { print_reduction(17, "stmt", ";"); }
    ;

unmatched
    : KW_IF LPAREN cond RPAREN stmt %prec LOWER_THAN_ELSE
        { print_reduction(17, "stmt", "stmt"); }
    | KW_IF LPAREN cond RPAREN matched KW_ELSE unmatched
        { print_reduction(17, "stmt", "stmt"); }
    ;

opt_exp
    : /* empty */
    | exp
    ;

/* exp -> lOrExp; */
exp
    : lOrExp
        { print_reduction(18, "exp", "lOrExp"); }
    ;

/* cond -> lOrExp; */
cond
    : lOrExp
        { print_reduction(19, "cond", "lOrExp"); }
    ;

/* lVal -> Ident; */
lVal
    : IDENT
        { print_reduction(20, "lVal", "Ident"); }
    ;

/* primaryExp -> '(' exp ')' | lVal | number; */
primaryExp
    : LPAREN exp RPAREN
        { print_reduction(21, "primaryExp", ")"); }
    | lVal
        { print_reduction(21, "primaryExp", "lVal"); }
    | number
        { print_reduction(21, "primaryExp", "number"); }
    ;

/* number -> IntConst | floatConst; */
number
    : INTCONST
        { print_reduction(22, "number", "IntConst"); }
    | FLOATCONST
        { print_reduction(22, "number", "floatConst"); }
    ;

/* unaryExp -> primaryExp | Ident '(' (funcRParams)? ')' | unaryOp unaryExp; */
unaryExp
    : primaryExp
        { print_reduction(23, "unaryExp", "primaryExp"); }
    | IDENT LPAREN opt_funcRParams RPAREN
        { print_reduction(23, "unaryExp", ")"); }
    | unaryOp unaryExp
        { print_reduction(23, "unaryExp", "unaryExp"); }
    ;

opt_funcRParams
    : /* empty */
    | funcRParams
    ;

/* unaryOp -> '+' | '-' | '!'; */
unaryOp
    : PLUS    { print_reduction(24, "unaryOp", "+"); }
    | MINUS   { print_reduction(24, "unaryOp", "-"); }
    | NOT     { print_reduction(24, "unaryOp", "!"); }
    ;

/* funcRParams -> funcRParam (',' funcRParam)*; */
funcRParams
    : funcRParam
        { print_reduction(25, "funcRParams", "funcRParam"); }
    | funcRParams COMMA funcRParam
        { print_reduction(25, "funcRParams", "funcFParam"); }
    ;

/* funcRParam -> exp; */
funcRParam
    : exp
        { print_reduction(26, "funcRParam", "exp"); }
    ;

/* mulExp -> unaryExp | mulExp ('*' | '/' | '%') unaryExp ; */
mulExp
    : unaryExp
        { print_reduction(27, "mulExp", "unaryExp"); }
    | mulExp MUL unaryExp
        { print_reduction(27, "mulExp", "*"); }
    | mulExp DIV unaryExp
        { print_reduction(27, "mulExp", "/"); }
    | mulExp MOD unaryExp
        { print_reduction(27, "mulExp", "%"); }
    ;

/* addExp -> mulExp | addExp ('+' | '-') mulExp; */
addExp
    : mulExp
        { print_reduction(28, "addExp", "mulExp"); }
    | addExp PLUS mulExp
        { print_reduction(28, "addExp", "+"); }
    | addExp MINUS mulExp
        { print_reduction(28, "addExp", "-"); }
    ;

/* relExp -> addExp | relExp ('<' | '>' | '<=' | '>=') addExp; */
relExp
    : addExp
        { print_reduction(29, "relExp", "addExp"); }
    | relExp LT addExp
        { print_reduction(29, "relExp", "<"); }
    | relExp GT addExp
        { print_reduction(29, "relExp", ">"); }
    | relExp LE addExp
        { print_reduction(29, "relExp", "<="); }
    | relExp GE addExp
        { print_reduction(29, "relExp", ">="); }
    ;

/* eqExp -> relExp | eqExp ('==' | '!=') relExp; */
eqExp
    : relExp
        { print_reduction(30, "eqExp", "relExp"); }
    | eqExp EQ relExp
        { print_reduction(30, "eqExp", "=="); }
    | eqExp NEQ relExp
        { print_reduction(30, "eqExp", "!="); }
    ;

/* lAndExp -> eqExp | lAndExp '&&' eqExp; */
lAndExp
    : eqExp
        { print_reduction(31, "lAndExp", "eqExp"); }
    | lAndExp AND eqExp
        { print_reduction(31, "lAndExp", "&&"); }
    ;

/* lOrExp -> lAndExp | lOrExp '||' lAndExp; */
lOrExp
    : lAndExp
        { print_reduction(32, "lOrExp", "lAndExp"); }
    | lOrExp OR lAndExp
        { print_reduction(32, "lOrExp", "||"); }
    ;

/* constExp -> addExp; */
constExp
    : addExp
        { print_reduction(33, "constExp", "addExp"); }
    ;

%%

void yyerror(const char* s) {
    (void)s;
    // On error, print once and exit with non-zero.
    print_line("Program", current_face_symbol[0] ? current_face_symbol : "", "error");
}
