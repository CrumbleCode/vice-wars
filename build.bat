@echo off
rem Builds build\TurfWar.asi (x64) with the MSVC tools of Visual Studio 2022. Developer use only.
setlocal
set VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat
if not exist "%VCVARS%" set VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat
call "%VCVARS%" >nul || exit /b 1
cd /d "%~dp0"
if not exist build mkdir build
set SDK=third_party\vicehook-sdk
cl /nologo /O2 /MT /std:c++17 /EHsc /W4 /WX /utf-8 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /D_CRT_SECURE_NO_WARNINGS /LD ^
  /I%SDK%\inc /Ithird_party\vise /Fobuild\ /Fe:build\TurfWar.asi src\turfwar.cpp ^
  /link %SDK%\lib\ViceHook.lib user32.lib gdi32.lib || exit /b 1
echo OK: build\TurfWar.asi
