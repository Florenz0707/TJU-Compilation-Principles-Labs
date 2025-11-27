#include "grammar.h"
#include "parser.h"
#include <stddef.h>

static Symbol epsilon_body[] = {};

// --- Production Rule Bodies (Matched/Unmatched for dangling else) ---

static Symbol r_program_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_compUnit}};
static Symbol r_compUnit_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_compUnitItem}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_compUnit}};

// compUnitItem
static Symbol r_compUnitItem_const_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_constDecl}};
static Symbol r_compUnitItem_void_func_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=KW_VOID}, {.type=SYMBOL_TERMINAL, .value.terminal=IDENT}, {.type=SYMBOL_TERMINAL, .value.terminal=LPAREN}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_funcFParams}, {.type=SYMBOL_TERMINAL, .value.terminal=RPAREN}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_block}};
static Symbol r_compUnitItem_type_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_bType}, {.type=SYMBOL_TERMINAL, .value.terminal=IDENT}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_var_or_func_suffix}};

// var_or_func_suffix
static Symbol r_var_or_func_suffix_var_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_varDefTail}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_varDef_list}, {.type=SYMBOL_TERMINAL, .value.terminal=SEMI}};
static Symbol r_var_or_func_suffix_func_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=LPAREN}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_funcFParams}, {.type=SYMBOL_TERMINAL, .value.terminal=RPAREN}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_block}};

// const/var decls
static Symbol r_constDecl_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=KW_CONST}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_bType}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_constDef}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_constDef_list}, {.type=SYMBOL_TERMINAL, .value.terminal=SEMI}};
static Symbol r_constDef_list_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=COMMA}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_constDef}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_constDef_list}};
static Symbol r_bType_int_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=KW_INT}};
static Symbol r_bType_float_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=KW_FLOAT}};
static Symbol r_constDef_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=IDENT}, {.type=SYMBOL_TERMINAL, .value.terminal=ASSIGN}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_constInitVal}};
static Symbol r_constInitVal_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_constExp}};

static Symbol r_varDef_list_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=COMMA}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_varDef}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_varDef_list}};
static Symbol r_varDef_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=IDENT}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_varDefTail}};
static Symbol r_varDefTail_init_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=ASSIGN}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_initVal}};
static Symbol r_initVal_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_exp}};

// func params
static Symbol r_funcFParams_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_funcFParam}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_funcFParam_list}};
static Symbol r_funcFParam_list_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=COMMA}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_funcFParam}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_funcFParam_list}};
static Symbol r_funcFParam_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_bType}, {.type=SYMBOL_TERMINAL, .value.terminal=IDENT}};

// block & items
static Symbol r_block_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=LBRACE}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_blockItem_list}, {.type=SYMBOL_TERMINAL, .value.terminal=RBRACE}};
static Symbol r_blockItem_list_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_blockItem}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_blockItem_list}};
static Symbol r_blockItem_decl_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_decl}};
static Symbol r_blockItem_stmt_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_stmt}};

// decl wrapper
static Symbol r_decl_const_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_constDecl}};
static Symbol r_decl_var_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_varDecl}};
static Symbol r_varDecl_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_bType}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_varDef}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_varDef_list}, {.type=SYMBOL_TERMINAL, .value.terminal=SEMI}};

// stmt -> matched | unmatched
static Symbol r_stmt_to_matched_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_matched}};
static Symbol r_stmt_to_unmatched_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_unmatched}};

// matched
static Symbol r_matched_block_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_block}};
static Symbol r_matched_ident_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=IDENT}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_stmt_prime}};
static Symbol r_stmt_empty_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=SEMI}};
static Symbol r_matched_return_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=KW_RETURN}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_exp_opt}, {.type=SYMBOL_TERMINAL, .value.terminal=SEMI}};
static Symbol r_matched_ifelse_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=KW_IF}, {.type=SYMBOL_TERMINAL, .value.terminal=LPAREN}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_cond}, {.type=SYMBOL_TERMINAL, .value.terminal=RPAREN}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_matched}, {.type=SYMBOL_TERMINAL, .value.terminal=KW_ELSE}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_matched}};

// unmatched
static Symbol r_unmatched_if_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=KW_IF}, {.type=SYMBOL_TERMINAL, .value.terminal=LPAREN}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_cond}, {.type=SYMBOL_TERMINAL, .value.terminal=RPAREN}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_stmt}};
static Symbol r_unmatched_ifelse_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=KW_IF}, {.type=SYMBOL_TERMINAL, .value.terminal=LPAREN}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_cond}, {.type=SYMBOL_TERMINAL, .value.terminal=RPAREN}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_matched}, {.type=SYMBOL_TERMINAL, .value.terminal=KW_ELSE}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_unmatched}};

// stmt_prime (after IDENT)
static Symbol r_stmt_prime_call_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=LPAREN}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_funcRParams}, {.type=SYMBOL_TERMINAL, .value.terminal=RPAREN}, {.type=SYMBOL_TERMINAL, .value.terminal=SEMI}};
static Symbol r_stmt_prime_assign_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=ASSIGN}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_exp}, {.type=SYMBOL_TERMINAL, .value.terminal=SEMI}};

// exp/cond and atoms
static Symbol r_exp_opt_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_exp}};
static Symbol r_exp_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_lOrExp}};
static Symbol r_cond_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_lOrExp}};
static Symbol r_lVal_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=IDENT}};
static Symbol r_primaryExp_paren_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=LPAREN}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_exp}, {.type=SYMBOL_TERMINAL, .value.terminal=RPAREN}};
static Symbol r_primaryExp_lval_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_lVal}};
static Symbol r_primaryExp_num_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_number}};
static Symbol r_number_int_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=INTCONST}};
static Symbol r_number_float_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=FLOATCONST}};
static Symbol r_unaryExp_primary_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_primaryExp}};
static Symbol r_unaryExp_call_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=IDENT}, {.type=SYMBOL_TERMINAL, .value.terminal=LPAREN}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_funcRParams}, {.type=SYMBOL_TERMINAL, .value.terminal=RPAREN}};
static Symbol r_unaryExp_op_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_unaryOp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_unaryExp}};
static Symbol r_unaryOp_plus_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=PLUS}};
static Symbol r_unaryOp_minus_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=MINUS}};
static Symbol r_unaryOp_not_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=NOT}};
static Symbol r_funcRParams_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_exp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_funcRParam_list}};
static Symbol r_funcRParam_list_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=COMMA}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_exp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_funcRParam_list}};

// left-factored expression chains
static Symbol r_mulExp_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_unaryExp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_mulExp_prime}};
static Symbol r_mulExp_prime_mul_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=MUL}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_unaryExp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_mulExp_prime}};
static Symbol r_mulExp_prime_div_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=DIV}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_unaryExp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_mulExp_prime}};
static Symbol r_mulExp_prime_mod_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=MOD}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_unaryExp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_mulExp_prime}};
static Symbol r_addExp_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_mulExp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_addExp_prime}};
static Symbol r_addExp_prime_plus_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=PLUS}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_mulExp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_addExp_prime}};
static Symbol r_addExp_prime_minus_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=MINUS}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_mulExp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_addExp_prime}};
static Symbol r_relExp_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_addExp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_relExp_prime}};
static Symbol r_relExp_prime_lt_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=LT}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_addExp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_relExp_prime}};
static Symbol r_relExp_prime_gt_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=GT}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_addExp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_relExp_prime}};
static Symbol r_relExp_prime_le_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=LE}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_addExp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_relExp_prime}};
static Symbol r_relExp_prime_ge_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=GE}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_addExp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_relExp_prime}};
static Symbol r_eqExp_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_relExp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_eqExp_prime}};
static Symbol r_eqExp_prime_eq_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=EQ}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_relExp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_eqExp_prime}};
static Symbol r_eqExp_prime_neq_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=NEQ}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_relExp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_eqExp_prime}};
static Symbol r_lAndExp_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_eqExp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_lAndExp_prime}};
static Symbol r_lAndExp_prime_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=AND}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_eqExp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_lAndExp_prime}};
static Symbol r_lOrExp_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_lAndExp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_lOrExp_prime}};
static Symbol r_lOrExp_prime_body[] = {{.type=SYMBOL_TERMINAL, .value.terminal=OR}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_lAndExp}, {.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_lOrExp_prime}};
static Symbol r_constExp_body[] = {{.type=SYMBOL_NON_TERMINAL, .value.non_terminal=NT_addExp}};

ProductionRule grammar_rules[] = {
    {NT_Program, r_program_body, 1},
    {NT_compUnit, r_compUnit_body, 2}, {NT_compUnit, epsilon_body, 0},
    {NT_compUnitItem, r_compUnitItem_const_body, 1}, {NT_compUnitItem, r_compUnitItem_void_func_body, 6}, {NT_compUnitItem, r_compUnitItem_type_body, 3},
    {NT_var_or_func_suffix, r_var_or_func_suffix_var_body, 3}, {NT_var_or_func_suffix, r_var_or_func_suffix_func_body, 4},
    {NT_decl, r_decl_const_body, 1}, {NT_decl, r_decl_var_body, 1},
    {NT_constDecl, r_constDecl_body, 5},
    {NT_varDecl, r_varDecl_body, 4},
    {NT_constDef_list, r_constDef_list_body, 3}, {NT_constDef_list, epsilon_body, 0},
    {NT_bType, r_bType_int_body, 1}, {NT_bType, r_bType_float_body, 1},
    {NT_constDef, r_constDef_body, 3},
    {NT_constInitVal, r_constInitVal_body, 1},
    {NT_varDef_list, r_varDef_list_body, 3}, {NT_varDef_list, epsilon_body, 0},
    {NT_varDef, r_varDef_body, 2},
    {NT_varDefTail, r_varDefTail_init_body, 2}, {NT_varDefTail, epsilon_body, 0},
    {NT_initVal, r_initVal_body, 1},
    {NT_funcFParams, r_funcFParams_body, 2}, {NT_funcFParams, epsilon_body, 0},
    {NT_funcFParam_list, r_funcFParam_list_body, 3}, {NT_funcFParam_list, epsilon_body, 0},
    {NT_funcFParam, r_funcFParam_body, 2},
    {NT_block, r_block_body, 3},
    {NT_blockItem_list, r_blockItem_list_body, 2}, {NT_blockItem_list, epsilon_body, 0},
    {NT_blockItem, r_blockItem_decl_body, 1}, {NT_blockItem, r_blockItem_stmt_body, 1},
    // stmt -> matched | unmatched
    {NT_stmt, r_stmt_to_matched_body, 1}, {NT_stmt, r_stmt_to_unmatched_body, 1},
    // matched
    {NT_matched, r_matched_block_body, 1},
    {NT_matched, r_matched_ident_body, 2},
    {NT_matched, r_stmt_empty_body, 1},
    {NT_matched, r_matched_return_body, 3},
    {NT_matched, r_matched_ifelse_body, 7},
    // unmatched
    {NT_unmatched, r_unmatched_if_body, 5},
    {NT_unmatched, r_unmatched_ifelse_body, 7},
    // stmt_prime
    {NT_stmt_prime, r_stmt_prime_assign_body, 3}, {NT_stmt_prime, r_stmt_prime_call_body, 4},
    // else_clause removed in matched/unmatched formulation
    {NT_exp_opt, r_exp_opt_body, 1}, {NT_exp_opt, epsilon_body, 0},
    {NT_exp, r_exp_body, 1},
    {NT_cond, r_cond_body, 1},
    {NT_lVal, r_lVal_body, 1},
    {NT_primaryExp, r_primaryExp_paren_body, 3}, {NT_primaryExp, r_primaryExp_lval_body, 1}, {NT_primaryExp, r_primaryExp_num_body, 1},
    {NT_number, r_number_int_body, 1}, {NT_number, r_number_float_body, 1},
    {NT_unaryExp, r_unaryExp_primary_body, 1}, {NT_unaryExp, r_unaryExp_call_body, 4}, {NT_unaryExp, r_unaryExp_op_body, 2},
    {NT_unaryOp, r_unaryOp_plus_body, 1}, {NT_unaryOp, r_unaryOp_minus_body, 1}, {NT_unaryOp, r_unaryOp_not_body, 1},
    {NT_funcRParams, r_funcRParams_body, 2}, {NT_funcRParams, epsilon_body, 0},
    {NT_funcRParam_list, r_funcRParam_list_body, 3}, {NT_funcRParam_list, epsilon_body, 0},
    {NT_mulExp, r_mulExp_body, 2},
    {NT_mulExp_prime, r_mulExp_prime_mul_body, 3}, {NT_mulExp_prime, r_mulExp_prime_div_body, 3}, {NT_mulExp_prime, r_mulExp_prime_mod_body, 3}, {NT_mulExp_prime, epsilon_body, 0},
    {NT_addExp, r_addExp_body, 2},
    {NT_addExp_prime, r_addExp_prime_plus_body, 3}, {NT_addExp_prime, r_addExp_prime_minus_body, 3}, {NT_addExp_prime, epsilon_body, 0},
    {NT_relExp, r_relExp_body, 2},
    {NT_relExp_prime, r_relExp_prime_lt_body, 3}, {NT_relExp_prime, r_relExp_prime_gt_body, 3}, {NT_relExp_prime, r_relExp_prime_le_body, 3}, {NT_relExp_prime, r_relExp_prime_ge_body, 3}, {NT_relExp_prime, epsilon_body, 0},
    {NT_eqExp, r_eqExp_body, 2},
    {NT_eqExp_prime, r_eqExp_prime_eq_body, 3}, {NT_eqExp_prime, r_eqExp_prime_neq_body, 3}, {NT_eqExp_prime, epsilon_body, 0},
    {NT_lAndExp, r_lAndExp_body, 2},
    {NT_lAndExp_prime, r_lAndExp_prime_body, 3}, {NT_lAndExp_prime, epsilon_body, 0},
    {NT_lOrExp, r_lOrExp_body, 2},
    {NT_lOrExp_prime, r_lOrExp_prime_body, 3}, {NT_lOrExp_prime, epsilon_body, 0},
    {NT_constExp, r_constExp_body, 1},
};

const int NUM_RULES = sizeof(grammar_rules) / sizeof(ProductionRule);

void initialize_grammar() {}
