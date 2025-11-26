@echo off
setlocal ENABLEDELAYEDEXPANSION
chcp 65001

REM Build and test (src only)
if not exist bin mkdir bin
if not exist out mkdir out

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
  echo [build] FAILED
  exit /b 1
)
echo [build] Done: bin\parser.exe

set "TESTDIR=tests"
set "OUTDIR=out"
set "LOG=%OUTDIR%\diff_summary.txt"
if exist "%LOG%" del "%LOG%" >nul 2>nul
set "FAIL=0"

for %%F in ("%TESTDIR%\*.sy") do (
  set "NAME=%%~nF"
  echo [run] %%F
  bin\parser.exe "%%F" > "%OUTDIR%\!NAME!.trace.txt" 2> "%OUTDIR%\!NAME!.err.txt"
  if exist "%TESTDIR%\!NAME!.ref" (
    fc "%OUTDIR%\!NAME!.trace.txt" "%TESTDIR%\!NAME!.ref" > "%OUTDIR%\!NAME!.diff.txt"
    if errorlevel 1 (
      echo !NAME!: MISMATCH >> "%LOG%"
      set "FAIL=1"
    ) else (
      echo !NAME!: OK >> "%LOG%"
      del "%OUTDIR%\!NAME!.diff.txt" >nul 2>nul
    )
  ) else (
    echo !NAME!: MISSING_REF >> "%LOG%"
    set "FAIL=1"
  )
)

if "%FAIL%"=="0" (
  echo [tests] ALL OK
  exit /b 0
) else (
  echo [tests] FAILED. See "%LOG%" and out/*.diff
  exit /b 2
)

endlocal
