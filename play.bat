@echo off
setlocal
cd /d "%~dp0"

set "GCC=C:\Users\User\AppData\Local\C++\ucrt64\bin\g++.exe"
set "MINGW_BIN=C:\Users\User\AppData\Local\C++\ucrt64\bin"
set "BUILD_DIR=%~dp0build\play\Release"

if not exist "%GCC%" (
    echo g++.exe was not found at:
    echo %GCC%
    goto failed
)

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