@echo off
setlocal enabledelayedexpansion

REM --- Compilation ---
echo Compiling LL(1) parser (src)...
gcc -o parser.exe src/main.c src/lexer.c src/parser.c src/grammar.c src/first_follow.c src/state.c -Wno-implicit-function-declaration
IF %ERRORLEVEL% NEQ 0 (
    echo Compilation failed.
    exit /b 1
)
echo Compilation successful.

REM --- Testing ---
echo.
echo Running tests...

set TEST_DIR=tests
set ALL_PASSED=1

FOR %%F IN (%TEST_DIR%\*.sy) DO (
    set SY_FILE=%%F
    set REF_FILE=%%~dpnF.ref
    set OUT_FILE=%%~dpnF.out

    echo -n "Testing !SY_FILE!: "

    .\parser.exe "!SY_FILE!" > "!OUT_FILE!"

    REM Compare output with reference file (fc)
    fc "!OUT_FILE!" "!REF_FILE!" > nul
    IF !ERRORLEVEL! EQU 0 (
        echo PASS
    ) ELSE (
        echo FAIL
        set ALL_PASSED=0
    )
)

REM --- Cleanup ---
echo.
echo Cleaning up...
del parser.exe
REM Keep .out files for inspection

IF !ALL_PASSED! EQU 1 (
    echo.
    echo All tests passed!
) ELSE (
    echo.
    echo Some tests failed.
)

endlocal
