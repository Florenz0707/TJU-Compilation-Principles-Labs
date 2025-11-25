%{
  #include "test.tab.h"
  #include <stdlib.h>
  int yyerror(char *errormsg);
%}

%%

[0-9]+  {
            yylval = atoi(yytext);
            return INTEGER;
        }

[-+\n]  return *yytext;

[ \t]   ;

.       yyerror("invalid character");

%%

int yywrap(void)
{
     return 1;
}
