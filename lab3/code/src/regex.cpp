#include "lexer/regex.h"
#include <stdexcept>
#include <algorithm>

namespace lx {

    RegexParser::RegexParser(const std::string &pattern, NFA &nfa) : s(pattern), i(0), nfa(nfa) {}

    bool RegexParser::atEnd() const {
        return this->i >= s.size();
    }

    char RegexParser::peek() const {
        return atEnd() ? '\0' : s[this->i];
    }

    char RegexParser::get() {
        return atEnd() ? '\0' : s[this->i++];
    }

    bool RegexParser::eat(char ch) {
        if (!atEnd() && s[i] == ch) {
            ++i;
            return true;
        }
        return false;
    }

    NFAFrag RegexParser::parse() { return parseAlt(); }

    NFAFrag RegexParser::parseAlt() {
        NFAFrag left = parseConcat();
        while (eat('|')) {
            NFAFrag right = parseConcat();
            left = buildAlt(left, right);
        }
        return left;
    }

    NFAFrag RegexParser::parseConcat() {
        std::vector <NFAFrag> seq;
        while (!atEnd() && peek() != ')' && peek() != '|') seq.push_back(parseQuantified());
        if (seq.empty()) {
            int s0 = nfa.newState();
            int s1 = nfa.newState();
            nfa.st[s0].eps.push_back(s1);
            return {s0, s1};
        }
        NFAFrag cur = seq[0];
        for (size_t k = 1; k < seq.size(); ++k) cur = buildConcat(cur, seq[k]);
        return cur;
    }

    NFAFrag RegexParser::parseQuantified() {
        NFAFrag base = parseAtom();
        while (!atEnd()) {
            if (eat('*')) base = buildStar(base);
            else if (eat('+')) base = buildPlus(base);
            else if (eat('?')) base = buildQuestion(base);
            else break;
        }
        return base;
    }

    unsigned char RegexParser::parseEscaped() {
        if (atEnd()) throw std::runtime_error("Unexpected end of pattern");
        char c = get();
        if (c == '\\') {
            if (atEnd()) throw std::runtime_error("Dangling escape");
            char e = get();
            switch (e) {
                case 'n': return '\n';
                case 't': return '\t';
                case 'r': return '\r';
                case 's': return ' ';
                default:  return (unsigned char)e;
            }
        }
        return (unsigned char)c;
    }

    NFAFrag RegexParser::parseAtom() {
        if (eat('(')) {
            NFAFrag inside = parseAlt();
            if (!eat(')')) throw std::runtime_error("Unmatched '('");
            return inside;
        }
        if (eat('[')) {
            CharSet set;
            bool neg = false;
            if (peek() == '^') {
                neg = true;
                get();
            }
            while (!atEnd() && peek() != ']') {
                unsigned char c = parseEscaped();
                if (!atEnd() && peek() == '-' && s[i + 1] != ']') {
                    get();
                    unsigned char c2 = parseEscaped();
                    for (int t = std::min<int>(c, c2); t <= std::max<int>(c, c2); ++t) set.bs.set(t);
                } else {
                    set.bs.set(c);
                }
            }
            if (!eat(']')) throw std::runtime_error("Unmatched '['");
            if (neg) { set.bs.flip(); }
            return buildCharSet(set);
        }
        if (eat('.')) {
            CharSet any;
            for (int c = 0; c < ASCII; c++) if (c != '\n') any.bs.set(c);
            return buildCharSet(any);
        }
        unsigned char c = parseEscaped();
        return buildCharSet(CharSet::singleton(c));
    }

// Thompson builders
    NFAFrag RegexParser::buildCharSet(const CharSet &set) {
        int s0 = nfa.newState();
        int s1 = nfa.newState();
        nfa.st[s0].trans.emplace_back(set, s1);
        return {s0, s1};
    }

    NFAFrag RegexParser::buildConcat(const NFAFrag &a, const NFAFrag &b) {
        nfa.st[a.accept].eps.push_back(b.start);
        return {a.start, b.accept};
    }

    NFAFrag RegexParser::buildAlt(const NFAFrag &a, const NFAFrag &b) {
        int s = nfa.newState();
        int t = nfa.newState();
        nfa.st[s].eps.push_back(a.start);
        nfa.st[s].eps.push_back(b.start);
        nfa.st[a.accept].eps.push_back(t);
        nfa.st[b.accept].eps.push_back(t);
        return {s, t};
    }

    NFAFrag RegexParser::buildStar(const NFAFrag &a) {
        int s = nfa.newState();
        int t = nfa.newState();
        nfa.st[s].eps.push_back(a.start);
        nfa.st[s].eps.push_back(t);
        nfa.st[a.accept].eps.push_back(a.start);
        nfa.st[a.accept].eps.push_back(t);
        return {s, t};
    }

    NFAFrag RegexParser::buildPlus(const NFAFrag &a) {
        NFAFrag star = buildStar(a);
        return {a.start, star.accept};
    }

    NFAFrag RegexParser::buildQuestion(const NFAFrag &a) {
        int s = nfa.newState();
        int t = nfa.newState();
        nfa.st[s].eps.push_back(a.start);
        nfa.st[s].eps.push_back(t);
        nfa.st[a.accept].eps.push_back(t);
        return {s, t};
    }

} // namespace lx
