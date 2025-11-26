#include "lexer_adapter.h"
#include "grammar.h"
#include "first_follow.h"
#include "parse_table.h"
#include "ll1_parser.h"
#include <cstdio>
#include <cstdlib>

int main(int argc, char **argv) {
    if (argc < 2) {
        std::fprintf(stderr, "Usage: %s <source.sy>\n", argv[0]);
        return 1;
    }
    const char *path = argv[1];
    FILE *fp = std::fopen(path, "r");
    if (!fp) {
        std::perror("fopen");
        return 2;
    }

    // Build grammar & table once
    Grammar g;
    g.build();
    FirstFollow ff;
    ff.compute(g);
    ParseTable tab;
    tab.build(g, ff);

    Lexer lex(fp);
    LL1Parser parser(g, ff, tab, lex);
    int rc = parser.parse();

    std::fclose(fp);
    return rc;
}
