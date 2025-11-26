@echo off
setlocal ENABLEDELAYEDEXPANSION

REM Build first
call "%~dp0build.bat"
if errorlevel 1 (
  echo [tests] Build failed. Abort.
  exit /b 1
)

set "OUTDIR=out"
if not exist "%OUTDIR%" mkdir "%OUTDIR%"

set "TESTDIR=tests"
set "FAIL=0"
set "LOG=%OUTDIR%\diff_summary.txt"
if exist "%LOG%" del "%LOG%" >nul 2>nul

for %%F in ("%TESTDIR%\*.sy") do (
  set "NAME=%%~nF"
  echo [tests] Running %%F ...
  bin\parser.exe "%%F" > "%OUTDIR%\!NAME!.trace" 2> "%OUTDIR%\!NAME!.err"
  if exist "%TESTDIR%\!NAME!.ref" (
    fc "%OUTDIR%\!NAME!.trace" "%TESTDIR%\!NAME!.ref" > "%OUTDIR%\!NAME!.diff"
    if errorlevel 1 (
      echo   [diff] MISMATCH for !NAME! ^(see "%OUTDIR%\!NAME!.diff"^)
      echo !NAME!: MISMATCH >> "%LOG%"
      set "FAIL=1"
    )
    if not errorlevel 1 (
      echo   [diff] OK
      echo !NAME!: OK >> "%LOG%"
      del "%OUTDIR%\!NAME!.diff" >nul 2>nul
    )
  ) else (
    echo   [warn] Missing reference file "%TESTDIR%\!NAME!.ref"
    echo !NAME!: MISSING_REF >> "%LOG%"
    set "FAIL=1"
  )
)

if "%FAIL%"=="0" (
  echo [tests] All tests passed.
  echo ALL_OK >> "%LOG%"
  exit /b 0
) else (
  echo [tests] Some tests FAILED. See "%LOG%" for summary.
  exit /b 2
)

endlocal
