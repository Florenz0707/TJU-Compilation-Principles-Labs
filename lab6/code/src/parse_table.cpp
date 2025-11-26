#include "parse_table.h"
#include <cstdio>

void ParseTable::build(const Grammar &g, const FirstFollow &ff) {
    // determine number of nonterminals
    int N = 0;
    for (auto &pr: g.prods) if (pr.lhs + 1 > N) N = pr.lhs + 1;
    table.assign(N, {});

    auto add_entry = [&](int A, int a, int pidx) {
        auto &row = table[A];
        auto it = row.find(a);
        if (it != row.end() && it->second != pidx) {
            // conflict
            // conflict: prefer first seen silently to keep stability
            return;
        }
        row[a] = pidx;
    };

    // Build by productions
    for (int i = 0; i < (int) g.prods.size(); ++i) {
        const auto &pr = g.prods[i];
        // compute FIRST of rhs
        FirstFollow::FirstSeq fs;
        fs.has_epsilon = true;
        for (size_t k = 0; k < pr.rhs.size(); ++k) {
            const auto &s = pr.rhs[k];
            if (s.kind == SymKind::Action || s.kind == SymKind::Epsilon) continue;
            if (s.kind == SymKind::Terminal) {
                fs.terms.insert(s.id);
                fs.has_epsilon = false;
                break;
            } else if (s.kind == SymKind::NonTerminal) {
                for (int t: ff.first[s.id]) fs.terms.insert(t);
                if (!ff.nullable[s.id]) {
                    fs.has_epsilon = false;
                    break;
                }
            } else if (s.kind == SymKind::End) {
                fs.terms.insert((int) TokenType::T_EOF);
                fs.has_epsilon = false;
                break;
            }
        }
        // fill entries for FIRST without epsilon
        for (int t: fs.terms) add_entry(pr.lhs, t, i);
        // if epsilon
        if (fs.has_epsilon) {
            for (int b: ff.follow[pr.lhs]) add_entry(pr.lhs, b, i);
        }
    }
}

int ParseTable::get(int nonterm, int terminal) const {
    if (nonterm < 0 || nonterm >= (int) table.size()) return -1;
    auto it = table[nonterm].find(terminal);
    if (it == table[nonterm].end()) return -1;
    return it->second;
}
