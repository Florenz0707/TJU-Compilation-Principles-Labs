#include "lexer/dfa.h"
#include <deque>
#include <algorithm>
#include <map>
#include <tuple>

namespace lx {

    static void
    epsilonClosure(const NFA &nfa, const std::vector<int> &in, std::vector<char> &vis, std::vector<int> &out) {
        std::deque<int> dq;
        for (int v: in)
            if (!vis[v]) {
                vis[v] = 1;
                dq.push_back(v);
                out.push_back(v);
            }
        while (!dq.empty()) {
            int u = dq.front();
            dq.pop_front();
            for (int v: nfa.st[u].eps)
                if (!vis[v]) {
                    vis[v] = 1;
                    dq.push_back(v);
                    out.push_back(v);
                }
        }
    }

    static std::vector<int> moveOn(const NFA &nfa, const std::vector<int> &states, unsigned char c) {
        std::vector<int> res;
        for (int u: states) {
            for (auto &e: nfa.st[u].trans) if (e.first.bs.test(c)) res.push_back(e.second);
        }
        std::sort(res.begin(), res.end());
        res.erase(std::unique(res.begin(), res.end()), res.end());
        return res;
    }

    struct VecHash {
        size_t operator()(const std::vector<int> &v) const

        noexcept {
            size_t h = 1469598103934665603ull; // FNV-like
            for (int x: v) { h ^= (size_t) x + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2); }
            return h;
        }
    };

    static void markAcceptFromNFASet(const NFA &nfa, const std::vector<int> &S, bool &isAcc, int &tokId, int &tokPrio) {
        isAcc = false;
        tokId = -1;
        tokPrio = INT_MAX;
        for (int s: S)
            if (nfa.tokenId[s] != -1) {
                int p = nfa.tokenPrior[s];
                if (!isAcc || p < tokPrio) {
                    isAcc = true;
                    tokPrio = p;
                    tokId = nfa.tokenId[s];
                }
            }
    }

    DFA nfaToDfa(const NFA &nfa) {
        DFA dfa;
        std::unordered_map<std::vector<int>, int, VecHash> id;
        std::vector <std::vector<int>> statesets;

        std::vector<int> startSetRaw = {0};
        std::vector<char> vis(nfa.st.size());
        std::vector<int> startSet;
        epsilonClosure(nfa, startSetRaw, vis, startSet);
        std::sort(startSet.begin(), startSet.end());

        auto addState = [&](const std::vector<int> &S) {
            auto it = id.find(S);
            if (it != id.end()) return it->second;
            int nid = (int) dfa.st.size();
            DFAState ds;
            ds.id = nid;
            ds.go.fill(-1);
            bool isAcc;
            int tokId, tokPrio;
            markAcceptFromNFASet(nfa, S, isAcc, tokId, tokPrio);
            ds.isAccept = isAcc;
            ds.tokenId = tokId;
            ds.tokenPrior = tokPrio;
            dfa.st.push_back(ds);
            id[S] = nid;
            statesets.push_back(S);
            return nid;
        };

        int startId = addState(startSet);
        dfa.start = startId;

        std::deque<int> q;
        q.push_back(startId);
        std::vector<char> seen(dfa.st.size(), 0);

        while (!q.empty()) {
            int u = q.front();
            q.pop_front();
            std::vector<int> S = statesets[u];
            for (int c = 0; c < ASCII; c++) {
                std::vector<int> moveSet = moveOn(nfa, S, (unsigned char) c);
                if (moveSet.empty()) continue;
                std::vector<char> vis2(nfa.st.size());
                std::vector<int> clos;
                epsilonClosure(nfa, moveSet, vis2, clos);
                std::sort(clos.begin(), clos.end());
                int vId = addState(clos);
                if ((int) seen.size() < (int) dfa.st.size()) seen.resize(dfa.st.size());
                if ((int) statesets.size() < (int) dfa.st.size()) statesets.resize(dfa.st.size());
                statesets[vId] = clos;
                if (!seen[vId]) {
                    seen[vId] = 1;
                    q.push_back(vId);
                }
                dfa.st[u].go[c] = vId;
            }
        }

        return dfa;
    }

    DFA minimizeDFA(const DFA &dfa) {
        int n = (int) dfa.st.size();
        if (n == 0) return dfa;

        std::map <std::tuple<bool, int, int>, std::vector<int>> groupsMap;
        for (int i = 0; i < n; i++) {
            auto key = std::make_tuple(dfa.st[i].isAccept, dfa.st[i].tokenId, dfa.st[i].tokenPrior);
            groupsMap[key].push_back(i);
        }
        std::vector <std::vector<int>> P;
        P.reserve(groupsMap.size());
        for (auto &kv: groupsMap) P.push_back(kv.second);

        std::vector<int> B(n, -1);
        for (int bi = 0; bi < (int) P.size(); ++bi) for (int s: P[bi]) B[s] = bi;

        std::deque <std::pair<int, int>> W;
        for (int bi = 0; bi < (int) P.size(); ++bi)
            for (int c = 0; c < ASCII; c++)
                W.emplace_back(bi, c);

        while (!W.empty()) {
            auto AC = W.front();
            W.pop_front();
            int A = AC.first;
            int c = AC.second;
            std::vector<int> X;
            std::vector<char> mark(n, 0);
            for (int s = 0; s < n; s++) {
                int v = dfa.st[s].go[c];
                if (v != -1 && B[v] == A) { mark[s] = 1; }
            }
            for (int s = 0; s < n; s++) if (mark[s]) X.push_back(s);
            if (X.empty()) continue;

            std::vector<char> inX(n, 0);
            for (int s: X) inX[s] = 1;
            int Psize = (int) P.size();
            for (int Y = 0; Y < Psize; ++Y) {
                std::vector<int> inter, diff;
                for (int s: P[Y]) (inX[s] ? inter : diff).push_back(s);
                if (!inter.empty() && !diff.empty()) {
                    P[Y] = inter;
                    int Y2 = (int) P.size();
                    P.push_back(diff);
                    for (int s: P[Y]) B[s] = Y;
                    for (int s: P[Y2]) B[s] = Y2;
                    for (int ch = 0; ch < ASCII; ++ch) {
                        W.emplace_back((int) (P[Y].size() <= P[Y2].size() ? Y : Y2), ch);
                    }
                }
            }
        }

        DFA m;
        m.st.resize(P.size());
        for (int bi = 0; bi < (int) P.size(); ++bi) {
            m.st[bi].id = bi;
            m.st[bi].go.fill(-1);
            int r = P[bi][0];
            m.st[bi].isAccept = dfa.st[r].isAccept;
            m.st[bi].tokenId = dfa.st[r].tokenId;
            m.st[bi].tokenPrior = dfa.st[r].tokenPrior;
        }
        for (int bi = 0; bi < (int) P.size(); ++bi) {
            int r = P[bi][0];
            for (int c = 0; c < ASCII; c++) {
                int v = dfa.st[r].go[c];
                if (v != -1) m.st[bi].go[c] = B[v];
            }
        }
        m.start = B[dfa.start];
        return m;
    }

} // namespace lx
