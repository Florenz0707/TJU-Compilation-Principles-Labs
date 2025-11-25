#pragma once

#include <string>
#include "lexer/nfa.h"

namespace lx {

    class RegexParser {
    public:
        RegexParser(const std::string &pattern, NFA &nfa);

        NFAFrag parse();

    private:
        std::string s;
        size_t i = 0;
        NFA &nfa;

        bool atEnd() const;

        char peek() const;

        char get();

        bool eat(char ch);

        NFAFrag parseAlt();

        NFAFrag parseConcat();

        NFAFrag parseQuantified();

        NFAFrag parseAtom();

        unsigned char parseEscaped();

        NFAFrag buildCharSet(const CharSet &set);

        NFAFrag buildConcat(const NFAFrag &a, const NFAFrag &b);

        NFAFrag buildAlt(const NFAFrag &a, const NFAFrag &b);

        NFAFrag buildStar(const NFAFrag &a);

        NFAFrag buildPlus(const NFAFrag &a);

        NFAFrag buildQuestion(const NFAFrag &a);
    };

} // namespace lx
