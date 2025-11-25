#include "lexer/tokens.h"
#include <algorithm>

namespace lx {

    const std::vector <std::string> keywords = {
            "int", "void", "return", "const", "main", "float", "if", "else"
    };

    const std::vector <std::string> symtab = {
            "int", "void", "return", "const", "main", "float", "if", "else",
            "+", "-", "*", "/", "%", "=", ">", "<", "==", "<=", ">=", "!=", "&&", "||",
            "(", ")", "{", "}", ";", ","
    };

    int symkind(const std::string &s) {
        for (int i = 0; i < (int) symtab.size(); ++i) if (s == symtab[i]) return i + 1;
        return 0;
    }

    static std::string literalToRegex(const std::string &lit) {
        std::string r;
        r.reserve(lit.size() * 2);
        for (char c: lit) {
            if (c == '|' || c == '*' || c == '+' || c == '?' || c == '(' || c == ')' || c == '[' || c == ']' ||
                c == '\\' || c == '.')
                r.push_back('\\');
            r.push_back(c);
        }
        return r;
    }

    std::vector <TokenRule> buildDefaultRules() {
        std::vector <TokenRule> rules;
        int pr = 0;
        // Operators (longer ops appear first but longest-match also handles it)
        std::vector <std::string> ops = {"==", "<=", ">=", "!=", "&&", "||", "+", "-", "*", "/", "%", "=", ">", "<"};
        for (const auto &op: ops) rules.push_back(TokenRule{"OP", literalToRegex(op), T_OP, pr++, symkind(op), op});
        // Separators
        std::vector <std::string> seps = {"(", ")", "{", "}", ";", ","};
        for (const auto &se: seps) rules.push_back(TokenRule{"SE", literalToRegex(se), T_SE, pr++, symkind(se), se});
        // FLOAT, INT, IDN
        std::string DIGIT = "[0-9]";
        std::string NZDIGIT = "[1-9]";
        std::string INT_BODY = NZDIGIT + DIGIT + "*"; // [1-9][0-9]*
        std::string FLOAT_RE = "(" + DIGIT + "|(" + INT_BODY + "))\\." + DIGIT + "+";
        rules.push_back(TokenRule{"FLOAT", FLOAT_RE, T_FLOAT, pr++, 0, ""});
        std::string INT_RE = "0|" + INT_BODY;
        rules.push_back(TokenRule{"INT", INT_RE, T_INT, pr++, 0, ""});
        std::string ID_RE = "[_A-Za-z][_A-Za-z0-9]*";
        rules.push_back(TokenRule{"IDN", ID_RE, T_IDN, pr++, 0, ""});
        return rules;
    }

} // namespace lx
