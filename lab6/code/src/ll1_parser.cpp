#include "ll1_parser.h"
#include <vector>

struct StackEntry {
    Symbol sym;
};

int LL1Parser::parse() {
    // Init stack: #, Program
    std::vector<StackEntry> st;
    st.push_back({ Symbol::END() });
    st.push_back({ Symbol::NT((int)NT::Program, "Program") });

    auto top = [&](){ return st.back().sym; };
    auto pop = [&](){ st.pop_back(); };
    auto push = [&](const Symbol& s){ st.push_back({s}); };

    bool error_reported = false;
    auto report_error_once = [&](){ if (!error_reported) { print_error_line(); error_reported = true; } };

    while (!st.empty()) {
        Symbol X = top();
        const Token& aTok = lex.peek();
        int a = (int)aTok.type;

        if (X.kind == SymKind::End) {
            if (aTok.type == TokenType::T_EOF) {
                // accept
                print_accept();
                return error_reported ? 1 : 0;
            } else {
                // discard input until EOF
                report_error_once();
                lex.next();
                continue;
            }
        }

        if (X.kind == SymKind::Action) {
            // execute reduction action
            pop();
            int aid = X.id;
            if (aid >=0 && aid < (int)gram.actions.size()) gram.actions[aid]();
            continue;
        }

        if (X.kind == SymKind::Epsilon) { pop(); continue; }

        if (X.kind == SymKind::Terminal) {
            if (a == X.id) { pop(); lex.next(); } // move printed by lexer
            else { report_error_once(); lex.next(); }
            continue;
        }

        // NonTerminal
        int A = X.id;
        int pidx = table.get(A, a);
        if (pidx < 0) {
            // panic-mode: if a in FOLLOW(A), pop A (A->ε), else discard a
            if (ff.follow[A].count(a)) { pop(); }
            else { report_error_once(); lex.next(); }
            continue;
        }
        // expand A -> alpha; push alpha in reverse
        pop();
        const auto& pr = gram.prods[pidx];
        for (int i = (int)pr.rhs.size()-1; i>=0; --i) {
            const Symbol& s = pr.rhs[i];
            if (s.kind == SymKind::Epsilon) continue;
            push(s);
        }
    }

    return error_reported ? 1 : 0;
}
