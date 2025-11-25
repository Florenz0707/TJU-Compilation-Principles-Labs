@echo off
setlocal ENABLEDELAYEDEXPANSION

cd /d %~dp0

rem Use UTF-8 code page for consistent diff output
chcp 65001 >nul 2>&1

rem Clean generated files
if exist parser.tab.c del /q parser.tab.c
if exist parser.tab.h del /q parser.tab.h
if exist lex.yy.c del /q lex.yy.c
if exist parser.exe del /q parser.exe

rem 1) bison
bison -d -o parser.tab.c parser.y
if errorlevel 1 (
  echo [ERROR] bison failed.
  exit /b 1
)

rem 2) flex
flex lex.l
if errorlevel 1 (
  echo [ERROR] flex failed.
  exit /b 1
)

rem 3) gcc
where gcc >nul 2>&1
if not %ERRORLEVEL%==0 (
  echo [ERROR] gcc not found in PATH. Please install MinGW/MinGW-w64 or use MSYS2.
  exit /b 1
)

gcc -o parser.exe main.c parser.tab.c lex.yy.c -D_CRT_SECURE_NO_WARNINGS
if errorlevel 1 (
  echo [ERROR] gcc compilation failed.
  exit /b 1
)

echo [INFO] Build succeeded.

rem Resolve target directory
set "TARGET=%~1"
if "%TARGET%"=="" (
  if exist ..\tests set "TARGET=..\tests"
)
if "%TARGET%"=="" set "TARGET=."

rem Normalize TARGET: strip surrounding quotes and trailing slashes/backslashes
for /f "usebackq tokens=*" %%Q in ('"%TARGET%"') do set "TARGET=%%~fQ"
:strip_trailing
if "%TARGET:~-1%"=="\" set "TARGET=%TARGET:~0,-1%" & goto strip_trailing
if "%TARGET:~-1%"=="/" set "TARGET=%TARGET:~0,-1%" & goto strip_trailing

if not exist "%TARGET%" (
  echo [ERROR] Target directory "%TARGET%" does not exist.
  exit /b 1
)

rem Prepare unified output directory
set "OUTDIR=%TARGET%\out"
if not exist "%OUTDIR%" mkdir "%OUTDIR%" >nul 2>&1

echo [INFO] Running on directory: "%TARGET%"

set /a passes=0
set /a fails=0
set /a missing=0

rem Detect GNU diff or git for Linux-style unified diff
set HAS_GIT=0
set HAS_DIFF=0
where git >nul 2>&1
if %ERRORLEVEL%==0 set HAS_GIT=1
where diff >nul 2>&1
if %ERRORLEVEL%==0 set HAS_DIFF=1

for %%F in ("%TARGET%\*.sy") do (
  set "name=%%~nF"
  set "dir=%%~dpF"
  echo ------------------------------------------------------------
  echo [RUN] %%~nxF

  .\parser.exe "%%F" > "%OUTDIR%\!name!.out"
  if errorlevel 1 (
    echo   [WARN] parser exit code non-zero for %%~nxF
  )

  if exist "%TARGET%\!name!.ref" (
    rem Always generate a diff file; prefer git, then diff, else fc. No ELSE chains.
    set "USED=0"
    set "DIFF_RC=0"

    if "!HAS_GIT!"=="1" (
      git --no-pager diff --no-index --text -u --ignore-cr-at-eol "%TARGET%\!name!.ref" "%OUTDIR%\!name!.out" > "%OUTDIR%\!name!.diff"
      set DIFF_RC=!ERRORLEVEL!
      set USED=1
      if !DIFF_RC! GEQ 2 (
        rem git diff failed; reset USED to try next tool
        set USED=0
      )
    )

    if "!USED!"=="0" (
      if "!HAS_DIFF!"=="1" (
        diff -u --strip-trailing-cr "%TARGET%\!name!.ref" "%OUTDIR%\!name!.out" > "%OUTDIR%\!name!.diff"
        set DIFF_RC=!ERRORLEVEL!
        set USED=2
      )
    )

    if "!USED!"=="0" (
      fc /n "%TARGET%\!name!.ref" "%OUTDIR%\!name!.out" > "%OUTDIR%\!name!.diff"
      set DIFF_RC=!ERRORLEVEL!
      set USED=3
    )

    rem Ensure identical files still produce a diff file with a note
    if "!DIFF_RC!"=="0" (
      for %%X in ("%OUTDIR%\!name!.diff") do (
        if %%~zX EQU 0 echo Files are identical > "%OUTDIR%\!name!.diff"
      )
    )

    rem Report result without ELSE
    if "!DIFF_RC!"=="1" (
      echo   [FAIL] Mismatch: !name!.ref vs out\!name!.out ^(diff at out\!name!.diff^)      set /a fails+=1
    )
    if "!DIFF_RC!"=="0" (
      echo   [PASS] Matched
      set /a passes+=1
    )
    if not "!DIFF_RC!"=="0" (
      if not "!DIFF_RC!"=="1" (
        echo   [WARN] Diff tool returned code !DIFF_RC!; see out\!name!.diff
      )
    )
  )

  if not exist "%TARGET%\!name!.ref" (
    echo   [MISS] Reference not found: "%TARGET%\!name!.ref"
    set /a missing+=1
  )
)

echo ------------------------------------------------------------

echo Summary: PASS=!passes!  FAIL=!fails!  REF-MISSING=!missing!

echo Outputs written into %OUTDIR% (.out files and .diff for each case)

endlocal
exit /b 0
