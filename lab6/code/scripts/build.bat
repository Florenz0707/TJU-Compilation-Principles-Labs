@echo off
setlocal ENABLEDELAYEDEXPANSION

REM Build parser.exe into bin\ using either ref/ (default) or src/ (pass "src")
if not exist bin mkdir bin

if /i "%1"=="src" goto build_src

:build_ref
echo [build] Building reference parser (Bison/Flex) from ref/ ...
gcc -std=c11 -O2 -o bin\parser.exe ^
  ref\parser.tab.c ^
  ref\lex.yy.c ^
  ref\main.c
if errorlevel 1 (
  echo [build] Build failed.
  exit /b 1
)
echo [build] Done: bin\parser.exe
exit /b 0

:build_src
echo [build] Building custom LL(1) parser from src/ ...
g++ -std=c++17 -O2 -Isrc -o bin\parser.exe ^
  src\print.cpp ^
  src\lexer_adapter.cpp ^
  src\main.cpp
if errorlevel 1 (
  echo [build] Build failed for src/.
  exit /b 1
) else (
  echo [build] Done: bin\parser.exe
  exit /b 0
)

endlocal
