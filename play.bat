@echo off
setlocal
cd /d "%~dp0"

set "SFML_ROOT=%~dp0SFML-3.1.0-windows-vc17-32-bit\SFML-3.1.0"
set "BUILD_DIR=%~dp0build\play\Release"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VSDEVCMD="

if exist "%VSWHERE%" (
    for /f "usebackq tokens=*" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
        set "VSDEVCMD=%%I\Common7\Tools\VsDevCmd.bat"
    )
)

if not defined VSDEVCMD (
    set "VSDEVCMD=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat"
)

if not exist "%VSDEVCMD%" (
    echo Visual Studio C++ Build Tools were not found.
    goto failed
)

if not exist "%SFML_ROOT%\include\SFML\Graphics.hpp" (
    echo SFML headers were not found in:
    echo %SFML_ROOT%
    goto failed
)

if not exist "%SFML_ROOT%\lib\sfml-graphics.lib" (
    echo SFML libraries were not found in:
    echo %SFML_ROOT%\lib
    goto failed
)

if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
call "%VSDEVCMD%" -arch=x86 -host_arch=x64
if errorlevel 1 goto failed

pushd "%BUILD_DIR%"
cl /nologo /std:c++17 /EHsc /MD /O2 /I"%~dp0include" /I"%SFML_ROOT%\include" ^
    "%~dp0src\Board.cpp" ^
    "%~dp0src\GameMode.cpp" ^
    "%~dp0src\GameSession.cpp" ^
    "%~dp0src\ItemManager.cpp" ^
    "%~dp0src\Renderer.cpp" ^
    "%~dp0src\Tetromino.cpp" ^
    "%~dp0src\main.cpp" ^
    /link /LIBPATH:"%SFML_ROOT%\lib" sfml-graphics.lib sfml-window.lib sfml-system.lib /OUT:tetris.exe
set "BUILD_RESULT=%ERRORLEVEL%"
popd
if not "%BUILD_RESULT%"=="0" goto failed

copy /Y "%SFML_ROOT%\bin\*.dll" "%BUILD_DIR%\" >nul
set "PATH=%SFML_ROOT%\bin;%PATH%"
start "" /D "%~dp0" "%BUILD_DIR%\tetris.exe"
exit /b 0

:failed
echo.
echo Tetris could not be built or started. Check the messages above.
pause
exit /b 1
