#include <iostream>
#include "lexer/lexer.h"
#include "lexer/tokens.h"

int main() {
    using namespace lx;
    auto rules = buildDefaultRules();
    Lexer lexer(rules);
    lexer.tokenize(std::cin, std::cout);
    return 0;
}
