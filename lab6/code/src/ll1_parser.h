#pragma once

#include "grammar.h"
#include "first_follow.h"
#include "parse_table.h"
#include "lexer_adapter.h"

class LL1Parser {
public:
    LL1Parser(const Grammar &g, const FirstFollow &ff, const ParseTable &tab, Lexer &lx)
            : gram(g), ff(ff), table(tab), lex(lx) {}

    int parse();

private:
    const Grammar &gram;
    const FirstFollow &ff;
    const ParseTable &table;
    Lexer &lex;
};
