#pragma once

#include <bitset>
#include <string>
#include <cctype>

namespace lx {

    static const int ASCII = 128;

    struct CharSet {
        std::bitset<ASCII> bs;

        CharSet() = default;

        static CharSet singleton(unsigned char c) {
            CharSet s;
            s.bs.set(c);
            return s;
        }

        static CharSet range(unsigned char a, unsigned char b) {
            CharSet s;
            for (int i = a; i <= b; i++) s.bs.set(i);
            return s;
        }

        static CharSet fromString(const std::string &chars) {
            CharSet s;
            for (unsigned char c: chars) s.bs.set(c);
            return s;
        }

        bool empty() const { return bs.none(); }
    };

    inline std::string toLowerStr(std::string s) {
        for (auto &c: s) c = (char) std::tolower((unsigned char) c);
        return s;
    }

    inline bool isLettersOnly(const std::string &s) {
        if (s.empty()) return false;
        for (char c: s)
            if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'))) return false;
        return true;
    }

} // namespace lx
