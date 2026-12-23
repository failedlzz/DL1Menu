@echo off
rem Builds DL1_Menu.dll. Double-click it and hope for the best.
cd /d "%~dp0"

where cmake >nul 2>nul
if errorlevel 1 goto nocmake
where git >nul 2>nul
if errorlevel 1 goto nogit

cmake -B build -A x64
if errorlevel 1 goto failed
cmake --build build --config Release
if errorlevel 1 goto failed

echo.
echo Done. Your DLL is at build\Release\DL1_Menu.dll
pause
exit /b 0

:nocmake
echo CMake not found. Install it and make sure it's on your PATH.
goto stop
:nogit
echo Git not found. Install it, it's needed to download ImGui and MinHook.
goto stop
:failed
echo.
echo Build failed. The actual error is somewhere above, have fun.
:stop
pause
exit /b 1
