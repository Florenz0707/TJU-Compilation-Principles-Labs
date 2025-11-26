#include "first_follow.h"
#include <algorithm>
#include <cstdio>

static int nonterm_count_from(const Grammar &g) {
    int maxlhs = -1;
    for (auto &p: g.prods) maxlhs = std::max(maxlhs, p.lhs);
    return maxlhs + 1;
}

void FirstFollow::compute(const Grammar &g) {
    int N = nonterm_count_from(g);
    first.assign(N, {});
    nullable.assign(N, false);
    follow.assign(N, {});

    // 1) FIRST + nullable
    bool changed = true;
    while (changed) {
        changed = false;
        for (auto &pr: g.prods) {
            int A = pr.lhs;
            bool all_nullable = true;
            for (auto &s: pr.rhs) {
                if (s.kind == SymKind::Action) continue; // ignore action
                if (s.kind == SymKind::Epsilon) { continue; }
                if (s.kind == SymKind::Terminal) {
                    if (first[A].insert(s.id).second) changed = true;
                    all_nullable = false; // terminal not nullable
                    break;
                } else if (s.kind == SymKind::NonTerminal) {
                    // FIRST(A) += FIRST(B)\{ε}
                    for (int t: first[s.id]) if (first[A].insert(t).second) changed = true;
                    if (!nullable[s.id]) {
                        all_nullable = false;
                        break;
                    }
                } else {
                    // End shouldn't be in grammar rhs
                    all_nullable = false;
                    break;
                }
            }
            if (all_nullable && !nullable[A]) {
                nullable[A] = true;
                changed = true;
            }
        }
    }

    // 2) FOLLOW: start symbol = Program
    if (N > 0) follow[(int) NT::Program].insert((int) TokenType::T_EOF);

    changed = true;
    while (changed) {
        changed = false;
        for (auto &pr: g.prods) {
            int A = pr.lhs;
            // trailer starts with FOLLOW(A)
            std::unordered_set<int> trailer = follow[A];
            for (int i = (int) pr.rhs.size() - 1; i >= 0; --i) {
                const Symbol &s = pr.rhs[i];
                if (s.kind == SymKind::Action) continue;
                if (s.kind == SymKind::NonTerminal) {
                    int B = s.id;
                    // FOLLOW(B) += trailer
                    for (int t: trailer) if (follow[B].insert(t).second) changed = true;
                    // update trailer = FIRST(B) \ {ε} U (if nullable(B) then trailer else {})
                    std::unordered_set<int> new_trailer = first[B];
                    // new_trailer already excludes epsilon by design (we don't store epsilon), keep union when nullable
                    if (nullable[B]) {
                        for (int t: trailer) new_trailer.insert(t);
                    }
                    trailer.swap(new_trailer);
                } else if (s.kind == SymKind::Terminal) {
                    trailer.clear();
                    trailer.insert(s.id);
                } else if (s.kind == SymKind::Epsilon) {
                    // keep trailer
                } else {
                    // End/action ignored
                }
            }
        }
    }
}

FirstFollow::FirstSeq
FirstFollow::first_of_sequence(const Grammar &g, const std::vector <Symbol> &rhs, size_t k) const {
    FirstSeq fs;
    fs.has_epsilon = true;
    for (size_t i = k; i < rhs.size(); ++i) {
        const Symbol &s = rhs[i];
        if (s.kind == SymKind::Action) continue;
        if (s.kind == SymKind::Epsilon) continue;
        if (s.kind == SymKind::Terminal) {
            fs.terms.insert(s.id);
            fs.has_epsilon = false;
            return fs;
        }
        if (s.kind == SymKind::NonTerminal) {
            for (int t: first[s.id]) fs.terms.insert(t);
            if (!nullable[s.id]) {
                fs.has_epsilon = false;
                return fs;
            }
            // else continue
        } else if (s.kind == SymKind::End) {
            fs.terms.insert((int) TokenType::T_EOF);
            fs.has_epsilon = false;
            return fs;
        }
    }
    // if we reach here, epsilon possible
    fs.has_epsilon = true;
    return fs;
}
