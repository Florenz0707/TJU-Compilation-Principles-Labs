#include <stdio.h>
#include <stdlib.h>

extern int yyparse(void);
extern FILE* yyin;

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <source.sy>\n", argv[0]);
        return 1;
    }
    const char* path = argv[1];
    yyin = fopen(path, "r");
    if (!yyin) {
        perror("fopen");
        return 2;
    }

    int rc = yyparse();

    fclose(yyin);
    return rc;
}
