@echo off
rem Builds build\sim.exe: the plugin in a make-believe game (tests\sim.cpp). Developer use only.
setlocal
set VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat
if not exist "%VCVARS%" set VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat
call "%VCVARS%" >nul 2>nul || exit /b 1
cd /d "%~dp0.."
if not exist build mkdir build
cl /nologo /Od /Zi /MTd /RTC1 /std:c++17 /EHsc /W3 /utf-8 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /D_CRT_SECURE_NO_WARNINGS ^
  /Ithird_party\vicehook-sdk\inc /Ithird_party\vise /Fobuild\sim.obj /Fdbuild\sim.pdb /Fe:build\sim.exe tests\sim.cpp /link user32.lib gdi32.lib || exit /b 1
echo OK: build\sim.exe
