#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"

// Enum for all non-terminal symbols in the grammar
typedef enum {
    NT_Program,
    NT_compUnit,
    NT_compUnitItem,
    NT_decl,
    NT_constDecl,
    NT_varDecl,
    NT_var_or_func_suffix,
    NT_constDef_list,
    NT_bType,
    NT_constDef,
    NT_constInitVal,
    NT_varDef_list,
    NT_varDef,
    NT_varDefTail,
    NT_initVal,
    NT_funcDef,
    NT_funcType,
    NT_funcFParams,
    NT_funcFParam_list,
    NT_funcFParam,
    NT_block,
    NT_blockItem_list,
    NT_blockItem,
    NT_stmt,
    NT_matched,
    NT_unmatched,
    NT_stmt_prime,
    NT_else_clause,
    NT_exp_opt,
    NT_exp,
    NT_cond,
    NT_lVal,
    NT_primaryExp,
    NT_number,
    NT_unaryExp,
    NT_unaryOp,
    NT_funcRParams,
    NT_funcRParam_list,
    NT_mulExp,
    NT_mulExp_prime,
    NT_addExp,
    NT_addExp_prime,
    NT_relExp,
    NT_relExp_prime,
    NT_eqExp,
    NT_eqExp_prime,
    NT_lAndExp,
    NT_lAndExp_prime,
    NT_lOrExp,
    NT_lOrExp_prime,
    NT_constExp,
    // No-ident expression path to disambiguate stmt starting tokens
    NT_exp_no_ident,
    NT_addExp_no_ident,
    NT_mulExp_no_ident,
    NT_unaryExp_no_ident,
    NT_primaryExp_no_ident,
    NUM_NON_TERMINALS
} NonTerminal;

// Type to distinguish between terminal and non-terminal symbols on the stack
typedef enum {
    SYMBOL_TERMINAL,
    SYMBOL_NON_TERMINAL
} SymbolType;

// A symbol on the parsing stack
typedef struct {
    SymbolType type;
    union {
        TokenType terminal;
        NonTerminal non_terminal;
    } value;
} Symbol;

// Function prototype for the parser
void parse(const char* source_code);

#endif // PARSER_H
