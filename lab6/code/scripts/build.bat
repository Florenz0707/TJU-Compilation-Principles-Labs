@echo off
setlocal ENABLEDELAYEDEXPANSION

REM Build parser.exe from src (table-driven LL(1))
if not exist bin mkdir bin

echo [build] Building table-driven LL(1) parser from src/ ...
g++ -std=c++17 -O2 -Isrc -o bin\parser.exe ^
  src\print.cpp ^
  src\lexer_adapter.cpp ^
  src\grammar.cpp ^
  src\first_follow.cpp ^
  src\parse_table.cpp ^
  src\ll1_parser.cpp ^
  src\main.cpp
if errorlevel 1 (
  echo [build] Build failed for src/.
  exit /b 1
)
echo [build] Done: bin\parser.exe
exit /b 0

endlocal
