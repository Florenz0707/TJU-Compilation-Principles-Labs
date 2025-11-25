#pragma once

#include <vector>
#include <climits>
#include "lexer/util.h"

namespace lx {

    struct NFAState {
        int id;
        std::vector<int> eps;
        std::vector<std::pair<CharSet, int>> trans;
    };

    struct NFAFrag {
        int start;
        int accept;
    };

    struct NFA {
        std::vector<NFAState> st;
        std::vector<int> tokenId;    // -1 if non-accepting
        std::vector<int> tokenPrior; // lower = higher priority

        int newState() {
            int id = (int) st.size();
            st.push_back(NFAState{id, {}, {}});
            tokenId.push_back(-1);
            tokenPrior.push_back(INT_MAX);
            return id;
        }
    };

} // namespace lx
