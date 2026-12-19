@echo off
setlocal
cd /d "%~dp0"

set "GCC=C:\Users\User\AppData\Local\C++\ucrt64\bin\gcc.exe"
if not exist "%GCC%" set "GCC=gcc"

"%GCC%" -std=c11 -Wall -Wextra main.c matrix_op.c -o matrix_test.exe -lm
if errorlevel 1 (
    echo.
    echo Build failed. Please check compiler errors above.
    pause
    exit /b 1
)

echo.
matrix_test.exe
echo.
pause
