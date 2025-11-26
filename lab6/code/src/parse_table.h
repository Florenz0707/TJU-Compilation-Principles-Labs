#pragma once

#include <vector>
#include <unordered_map>
#include <utility>
#include "grammar.h"
#include "first_follow.h"

// Parse table: for each NonTerminal (row), map Terminal (including EOF) -> production index
struct ParseTable {
    // rows by nonterminal id, map terminal token id -> production index in Grammar::prods
    std::vector <std::unordered_map<int, int>> table;

    void build(const Grammar &g, const FirstFollow &ff);

    int get(int nonterm, int terminal) const; // -1 if empty
};
