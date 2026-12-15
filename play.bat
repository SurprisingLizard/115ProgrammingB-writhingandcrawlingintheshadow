@echo off
setlocal
cd /d "%~dp0"

set "SFML_ROOT=%~dp0SFML-3.1.0-windows-vc17-32-bit\SFML-3.1.0"
if defined SFML_DIR for %%I in ("%SFML_DIR%\..\..\..") do set "SFML_ROOT=%%~fI"
set "BUILD_DIR=%~dp0build\play\Release"

where cmake >nul 2>nul
if errorlevel 1 (
    echo CMake was not found. Install CMake or add it to PATH.
    goto failed
)

if not exist "%SFML_ROOT%\lib\cmake\SFML\SFMLConfig.cmake" (
    echo SFML 3 was not found at:
    echo %SFML_ROOT%
    echo Set SFML_DIR to the SFML 3 CMake package directory, or install it
    echo under the project's SFML-3.1.0-windows-vc17-32-bit folder.
    goto failed
)

cmake -S "%~dp0" -B "%~dp0build\play" -G "Visual Studio 17 2022" -A Win32 -DSFML_DIR="%SFML_ROOT%\lib\cmake\SFML"
if errorlevel 1 goto failed

cmake --build "%~dp0build\play" --config Release
if errorlevel 1 goto failed

if exist "%SFML_ROOT%\bin\*.dll" copy /Y "%SFML_ROOT%\bin\*.dll" "%BUILD_DIR%\" >nul
start "" /D "%~dp0" "%BUILD_DIR%\tetris.exe"
exit /b 0

:failed
echo.
echo Tetris could not be built or started. Check the messages above.
pause
exit /b 1