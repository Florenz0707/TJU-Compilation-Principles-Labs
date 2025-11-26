#include "ll1_parser.h"
#include <vector>

struct StackEntry {
    Symbol sym;
};

// Helpers to find specific productions for directed lookahead, as the table might have conflicts.
static int find_prod_by_prefix(const Grammar& g, NT lhs, const std::vector<SymKind>& prefix_kinds, const std::vector<int>& prefix_ids) {
    auto it = g.prods_by_lhs.find((int)lhs);
    if (it == g.prods_by_lhs.end()) return -1;

    for (int pidx : it->second) {
        const auto& rhs = g.prods[pidx].rhs;
        if (rhs.size() < prefix_kinds.size()) continue;
        bool match = true;
        for (size_t i = 0; i < prefix_kinds.size(); ++i) {
            if (rhs[i].kind != prefix_kinds[i] || (prefix_ids.size() > i && rhs[i].id != prefix_ids[i])) {
                match = false;
                break;
            }
        }
        if (match) return pidx;
    }
    return -1;
}

int LL1Parser::parse() {
    std::vector<StackEntry> st;
    st.push_back({ Symbol::END() });
    st.push_back({ Symbol::NT((int)NT::Program, "Program") });

    auto top = [&](){ return st.back().sym; };
    auto pop = [&](){ st.pop_back(); };
    auto push = [&](const Symbol& s){ st.push_back({s}); };

    while (!st.empty()) {
        Symbol X = top();
        const Token& aTok = lex.peek();
        int a = (int)aTok.type;

        if (X.kind == SymKind::End) {
            if (aTok.type == TokenType::T_EOF) {
                print_accept();
                return 0;
            }
            lex.next();
            continue;
        }

        if (X.kind == SymKind::Action) {
            pop();
            if (X.id >= 0 && X.id < (int)gram.actions.size()) gram.actions[X.id]();
            continue;
        }

        if (X.kind == SymKind::Epsilon) { pop(); continue; }

        if (X.kind == SymKind::Terminal) {
            if (a == X.id) {
                pop();
                lex.next();
            } else {
                // Mismatch: pop expected symbol from stack AND consume unexpected input to force progress
                pop();
                lex.next();
            }
            continue;
        }

        int A = X.id;
        int pidx = -1;

        // Directed lookahead for LL(1) conflicts
        if (A == (int)NT::Stmt && a == (int)TokenType::IDENT) {
            if (lex.peek(2).type == TokenType::ASSIGN) {
                pidx = find_prod_by_prefix(gram, NT::Stmt, {SymKind::NonTerminal}, {(int)NT::LVal});
            } else {
                pidx = find_prod_by_prefix(gram, NT::Stmt, {SymKind::NonTerminal}, {(int)NT::Exp});
            }
        }
        if (pidx < 0) {
            pidx = table.get(A, a);
        }

        if (pidx < 0) {
            if (ff.follow[A].count(a)) { pop(); }
            else { lex.next(); }
            continue;
        }

        pop();
        const auto& pr = gram.prods[pidx];
        for (int i = (int)pr.rhs.size() - 1; i >= 0; --i) {
            const Symbol& s = pr.rhs[i];
            if (s.kind != SymKind::Epsilon) {
                push(s);
            }
        }
    }
    return 0;
}
