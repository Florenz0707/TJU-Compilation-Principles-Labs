#include "lexer/lexer.h"
#include "lexer/regex.h"
#include "lexer/nfa.h"
#include <sstream>
#include <iostream>

namespace lx {

    Lexer::Lexer(const std::vector <TokenRule> &rs) : rules(rs) {
        // Build combined NFA from rules, then DFA, then minimized DFA
        NFA nfa;
        int start = nfa.newState();
        for (int i = 0; i < (int) rules.size(); ++i) {
            RegexParser rp(rules[i].regex, nfa);
            NFAFrag f = rp.parse();
            nfa.tokenId[f.accept] = i;
            nfa.tokenPrior[f.accept] = rules[i].priority;
            nfa.st[start].eps.push_back(f.start);
        }
        DFA d = nfaToDfa(nfa);
        dfa = minimizeDFA(d);
    }

    Lexer::MatchRes Lexer::matchLongest(const std::string &s, size_t pos) const {
        int state = dfa.start;
        int lastAcceptLen = -1;
        int lastRule = -1;
        int lastPrio = INT_MAX;
        int i = 0;
        while (pos + i < s.size()) {
            unsigned char c = (unsigned char) s[pos + i];
            int ns = (state == -1 ? -1 : dfa.st[state].go[c]);
            if (ns == -1) break;
            state = ns;
            if (dfa.st[state].isAccept) {
                int rid = dfa.st[state].tokenId;
                int pr = dfa.st[state].tokenPrior;
                if (i + 1 > lastAcceptLen || (i + 1 == lastAcceptLen && pr < lastPrio)) {
                    lastAcceptLen = i + 1;
                    lastRule = rid;
                    lastPrio = pr;
                }
            }
            i++;
        }
        MatchRes r;
        if (lastAcceptLen != -1) {
            r.ok = true;
            r.len = lastAcceptLen;
            r.ruleId = lastRule;
        }
        return r;
    }

    void Lexer::tokenize(std::istream &in, std::ostream &out) const {
        std::ostringstream oss;
        oss << in.rdbuf();
        std::string input = oss.str();
        int line = 1, col = 1;
        size_t pos = 0, n = input.size();
        while (pos < n) {
            char ch = input[pos];
            if (ch == ' ' || ch == '\t') {
                col++;
                pos++;
                continue;
            }
            if (ch == '\n') {
                line++;
                col = 1;
                pos++;
                continue;
            }
            if (ch == '\r') {
                if (pos + 1 < n && input[pos + 1] == '\n') {
                    pos += 2;
                    line++;
                    col = 1;
                    continue;
                }
                else {
                    pos++;
                    line++;
                    col = 1;
                    continue;
                }
            }
            auto mr = matchLongest(input, pos);
            if (!mr.ok) {
                out << std::string(1, ch) << "\t<ERROR," << line << "," << col << ">\n";
                col++;
                pos++;
                continue;
            }
            std::string lexeme = input.substr(pos, mr.len);
            const TokenRule &rule = rules[mr.ruleId];
            switch (rule.type) {
                case T_OP:
                    out << lexeme << "\t<OP," << symkind(lexeme) << ">\n";
                    break;
                case T_SE:
                    out << lexeme << "\t<SE," << symkind(lexeme) << ">\n";
                    break;
                case T_INT:
                    out << lexeme << "\t<INT," << lexeme << ">\n";
                    break;
                case T_FLOAT:
                    out << lexeme << "\t<FLOAT," << lexeme << ">\n";
                    break;
                case T_IDN: {
                    if (isLettersOnly(lexeme)) {
                        std::string low = toLowerStr(lexeme);
                        int kind = symkind(low);
                        if (kind != 0) {
                            out << lexeme << "\t<KW," << kind << ">\n";
                            col += (int) mr.len;
                            pos += mr.len;
                            continue;
                        }
                    }
                    out << lexeme << "\t<IDN," << lexeme << ">\n";
                    break;
                }
                default:
                    break;
            }
            col += (int) mr.len;
            pos += mr.len;
        }
    }

} // namespace lx
