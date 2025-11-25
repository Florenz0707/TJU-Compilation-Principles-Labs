#pragma once

#include <string>
#include <vector>

namespace lx {

    enum TokenType {
        T_KW = 1, T_IDN, T_OP, T_SE, T_INT, T_FLOAT
    };

    struct TokenRule {
        std::string name;
        std::string regex;
        TokenType type;
        int priority;
        int auxKind;        // usually symtab kind for OP/SE
        std::string literal; // literal form if any
    };

    extern const std::vector<std::string> keywords;
    extern const std::vector<std::string> symtab;

    int symkind(const std::string &s);

// Build default rules equivalent to original lex.l
    std::vector<TokenRule> buildDefaultRules();

} // namespace lx
