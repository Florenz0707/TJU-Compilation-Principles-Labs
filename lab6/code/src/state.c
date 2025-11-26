#include "state.h"
#include <stdio.h>
#include <string.h>

// --- Shared Global State ---
int action_seq = 0;
char current_face_symbol[256] = "";

// --- Private Print Function ---
static void print_line(const char* stack_top, const char* face, const char* act) {
    ++action_seq;
    printf("%d\t%s#%s\t%s\n", action_seq, stack_top, face, act);
}

// --- Public Print Functions ---
void set_face_symbol(const char* s) {
    if (s) {
        strncpy(current_face_symbol, s, sizeof(current_face_symbol) - 1);
        current_face_symbol[sizeof(current_face_symbol) - 1] = '\0';
    } else {
        current_face_symbol[0] = '\0';
    }
}

void print_move(const char* stack_top_token_name) {
    print_line(stack_top_token_name, current_face_symbol, "move");
}

void print_reduction(int rule_no, const char* lhs_str, const char* rhs_str) {
    (void)rule_no; // Keep rule_no for reference, but don't print it.
    print_line(lhs_str, rhs_str, "reduction");
}

void print_accept() {
    print_line("Program", "EOF", "accept");
}

void print_error(const char* message) {
    print_line("Program", current_face_symbol, message);
}

// --- Name Conversion Functions ---
const char* token_type_to_string(TokenType type) {
    switch (type) {
        case KW_INT: return "int";
        case KW_VOID: return "void";
        case KW_RETURN: return "return";
        case KW_CONST: return "const";
        case KW_FLOAT: return "float";
        case KW_IF: return "if";
        case KW_ELSE: return "else";
        case IDENT: return "Ident";
        case INTCONST: return "IntConst";
        case FLOATCONST: return "floatConst";
        case PLUS: return "+";
        case MINUS: return "-";
        case MUL: return "*";
        case DIV: return "/";
        case MOD: return "%";
        case ASSIGN: return "=";
        case EQ: return "==";
        case NEQ: return "!=";
        case LE: return "<=";
        case GE: return ">=";
        case LT: return "<";
        case GT: return ">";
        case AND: return "&&";
        case OR: return "||";
        case NOT: return "!";
        case LPAREN: return "(";
        case RPAREN: return ")";
        case LBRACE: return "{";
        case RBRACE: return "}";
        case SEMI: return ";";
        case COMMA: return ",";
        case END_OF_FILE: return "EOF";
        default: return "ERROR";
    }
}

const char* non_terminal_to_string(NonTerminal nt) {
    switch (nt) {
        case NT_Program: return "Program";
        case NT_compUnit: return "compUnit";
        case NT_compUnitItem: return "compUnitItem";
        case NT_decl: return "decl";
        case NT_constDecl: return "constDecl";
        case NT_varDecl: return "varDecl";
        case NT_var_or_func_suffix: return "var_or_func_suffix";
        case NT_constDef_list: return "constDef_list";
        case NT_bType: return "bType";
        case NT_constDef: return "constDef";
        case NT_constInitVal: return "constInitVal";
        case NT_varDef_list: return "varDef_list";
        case NT_varDef: return "varDef";
        case NT_varDefTail: return "varDefTail";
        case NT_initVal: return "initVal";
        case NT_funcDef: return "funcDef";
        case NT_funcType: return "funcType";
        case NT_funcFParams: return "funcFParams";
        case NT_funcFParam_list: return "funcFParam_list";
        case NT_funcFParam: return "funcFParam";
        case NT_block: return "block";
        case NT_blockItem_list: return "blockItem_list";
        case NT_blockItem: return "blockItem";
        case NT_stmt: return "stmt";
        case NT_stmt_prime: return "stmt_prime";
        case NT_else_clause: return "else_clause";
        case NT_exp_opt: return "exp_opt";
        case NT_exp: return "exp";
        case NT_cond: return "cond";
        case NT_lVal: return "lVal";
        case NT_primaryExp: return "primaryExp";
        case NT_number: return "number";
        case NT_unaryExp: return "unaryExp";
        case NT_unaryOp: return "unaryOp";
        case NT_funcRParams: return "funcRParams";
        case NT_funcRParam_list: return "funcRParam_list";
        case NT_mulExp: return "mulExp";
        case NT_mulExp_prime: return "mulExp_prime";
        case NT_addExp: return "addExp";
        case NT_addExp_prime: return "addExp_prime";
        case NT_relExp: return "relExp";
        case NT_relExp_prime: return "relExp_prime";
        case NT_eqExp: return "eqExp";
        case NT_eqExp_prime: return "eqExp_prime";
        case NT_lAndExp: return "lAndExp";
        case NT_lAndExp_prime: return "lAndExp_prime";
        case NT_lOrExp: return "lOrExp";
        case NT_lOrExp_prime: return "lOrExp_prime";
        case NT_constExp: return "constExp";
        default: return "UnknownNT";
    }
}
