#pragma once

#include "lexer_adapter.h"
#include <string>

class Parser {
public:
    explicit Parser(Lexer &lx) : lex(lx) {}

    int parse();

private:
    Lexer &lex;
    bool error_reported = false;

    // utilities
    const Token &LA();

    bool match(TokenType t);

    void expect(TokenType t);

    void report_error_once();

    // grammar
    void Program();

    void compUnit();

    void compUnitItem();

    // decl family
    void constDecl(bool wrap_decl = false);

    void bType(std::string &out_hint);

    void constDef();

    void constInitVal();

    void varDecl(bool wrap_decl = false);

    void varDef();

    void initVal();

    // func
    void funcDef_after_void_or_type(const std::string &ret_hint);

    void opt_funcFParams();

    void funcFParams();

    void funcFParam();

    // block / stmt
    void block();

    void opt_block_items();

    void blockItem();

    void stmt();

    void matched();

    void unmatched();

    void opt_exp();

    // exp family
    void exp();

    void cond();

    void lVal();

    void primaryExp();

    void number();

    void unaryExp();

    void opt_funcRParams();

    void funcRParams();

    void funcRParam();

    void unaryOp();

    void mulExp();

    void addExp();

    void relExp();

    void eqExp();

    void lAndExp();

    void lOrExp();

    void constExp();
};
