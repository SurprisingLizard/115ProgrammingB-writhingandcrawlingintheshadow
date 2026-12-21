@echo off
setlocal
cd /d "%~dp0"

set "PORTABLE_EXE=%~dp0dist\tetris.exe"
if /I not "%~1"=="--rebuild" (
    if exist "%PORTABLE_EXE%" (
        start "" /D "%~dp0dist" "%PORTABLE_EXE%"
        exit /b 0
    )
)

set "GCC="
if exist "%LOCALAPPDATA%\C++\ucrt64\bin\g++.exe" set "GCC=%LOCALAPPDATA%\C++\ucrt64\bin\g++.exe"
if not defined GCC if exist "C:\msys64\ucrt64\bin\g++.exe" set "GCC=C:\msys64\ucrt64\bin\g++.exe"
if not defined GCC (
    for /f "delims=" %%I in ('where g++.exe 2^>nul') do (
        if not defined GCC set "GCC=%%I"
    )
)

if not defined GCC (
    echo g++.exe was not found in %%LOCALAPPDATA%%\C++\ucrt64\bin, C:\msys64\ucrt64\bin, or PATH.
    echo Please install MSYS2 UCRT64 with SFML 3, or download the prebuilt package from GitHub Releases.
    goto failed
)

for %%I in ("%GCC%") do set "MINGW_BIN=%%~dpI"
set "BUILD_DIR=%~dp0build\play\Release"
if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"

"%GCC%" -std=c++17 -O2 ^
    src\Board.cpp ^
    src\GameMode.cpp ^
    src\GameSession.cpp ^
    src\ItemManager.cpp ^
    src\NetworkManager.cpp ^
    src\Renderer.cpp ^
    src\Tetromino.cpp ^
    src\main.cpp ^
    -Iinclude ^
    -o "%BUILD_DIR%\tetris.exe" ^
    -lsfml-graphics -lsfml-window -lsfml-system -lsfml-network

if errorlevel 1 goto failed

set "PATH=%MINGW_BIN%;%PATH%"
start "" /D "%~dp0" "%BUILD_DIR%\tetris.exe"
exit /b 0

:failed
echo.
echo Tetris could not be built or started. Check the messages above.
pause
exit /b 1