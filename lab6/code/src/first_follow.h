#pragma once

#include <vector>
#include <unordered_set>
#include "grammar.h"

struct FirstFollow {
    // FIRST for nonterminals: set of terminal token ids; epsilon bits
    std::vector <std::unordered_set<int>> first;
    std::vector<bool> nullable;

    // FOLLOW for nonterminals: set of terminal token ids
    std::vector <std::unordered_set<int>> follow;

    void compute(const Grammar &g);

    // FIRST of a RHS sequence starting at index k (terminals set + epsilon flag)
    struct FirstSeq {
        std::unordered_set<int> terms;
        bool has_epsilon = false;
    };

    FirstSeq first_of_sequence(const Grammar &g, const std::vector <Symbol> &rhs, size_t k) const;
};
