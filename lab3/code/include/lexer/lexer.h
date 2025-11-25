#pragma once

#include <string>
#include <vector>
#include <istream>
#include <ostream>
#include "lexer/dfa.h"
#include "lexer/tokens.h"
#include "lexer/util.h"

namespace lx {

    class Lexer {
    public:
        explicit Lexer(const std::vector<TokenRule> &rules);

        struct MatchRes {
            bool ok = false;
            int len = 0;
            int ruleId = -1;
        };

        MatchRes matchLongest(const std::string &s, size_t pos) const;

        // Tokenize from istream to ostream with line/col tracking and required output format
        void tokenize(std::istream &in, std::ostream &out) const;

    private:
        std::vector<TokenRule> rules; // index == rule id
        DFA dfa;
    };

} // namespace lx
