#pragma once

#include <array>
#include <vector>
#include <climits>
#include <unordered_map>
#include "lexer/nfa.h"
#include "lexer/util.h"

namespace lx {

    struct DFAState {
        int id{};
        std::array<int, ASCII> go{}; // -1 for no transition
        bool isAccept = false;
        int tokenId = -1;
        int tokenPrior = INT_MAX;
    };

    struct DFA {
        std::vector<DFAState> st;
        int start = -1;
    };

    DFA nfaToDfa(const NFA &nfa);

    DFA minimizeDFA(const DFA &dfa);

} // namespace lx
