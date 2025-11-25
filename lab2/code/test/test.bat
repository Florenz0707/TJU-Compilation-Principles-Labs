@echo off
chcp 65001

SETLOCAL EnableDelayedExpansion
flex .\lex.l
gcc .\lex.yy.c -o lex
rm .\result.txt

for /r %%i in (*.sy) do (
    set "filename=%%~ni"
    set "input=!filename!.sy"
    set "output=!filename!.txt"
    .\lex.exe < "!input!" > "!output!"
    fc "!filename!.ref" "!output!" >> "result.txt"
)
