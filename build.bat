@echo off
setlocal
rem ============================================================================
rem  build.bat - locate Visual Studio and build with MSVC x64
rem  output: bin\tablegen.exe, bin\demo.exe  (with /Zi debug info for VS Code F5)
rem ============================================================================

set "VS22=%ProgramFiles%\Microsoft Visual Studio\2022"
set "VS19=%ProgramFiles(x86)%\Microsoft Visual Studio\2019"
set "VCVARS=VC\Auxiliary\Build\vcvars64.bat"

if not defined VSPATH if exist "%VS22%\Enterprise\%VCVARS%"   set "VSPATH=%VS22%\Enterprise"
if not defined VSPATH if exist "%VS22%\Professional\%VCVARS%" set "VSPATH=%VS22%\Professional"
if not defined VSPATH if exist "%VS22%\Community\%VCVARS%"    set "VSPATH=%VS22%\Community"
if not defined VSPATH if exist "%VS22%\BuildTools\%VCVARS%"   set "VSPATH=%VS22%\BuildTools"
if not defined VSPATH if exist "%VS19%\Enterprise\%VCVARS%"   set "VSPATH=%VS19%\Enterprise"
if not defined VSPATH if exist "%VS19%\Professional\%VCVARS%" set "VSPATH=%VS19%\Professional"
if not defined VSPATH if exist "%VS19%\Community\%VCVARS%"    set "VSPATH=%VS19%\Community"
if not defined VSPATH if exist "%VS19%\BuildTools\%VCVARS%"   set "VSPATH=%VS19%\BuildTools"

if not defined VSPATH echo [build] Visual Studio 2019/2022 with C++ tools not found.
if not defined VSPATH exit /b 1

echo [build] using: %VSPATH%
call "%VSPATH%\%VCVARS%" >nul 2>&1
if errorlevel 1 exit /b 1

if not exist bin mkdir bin

cl /nologo /std:c++17 /EHsc /W4 /utf-8 /Zi /Od /Fobin\ /Fdbin\ /Fe:bin\tablegen.exe tools\tablegen.cpp
if errorlevel 1 exit /b 1

cl /nologo /std:c++17 /EHsc /W4 /utf-8 /Zi /Od /Fobin\ /Fdbin\ /Fe:bin\demo.exe examples\demo.cpp src\StringTable.cpp src\LocalizationManager.cpp
if errorlevel 1 exit /b 1

echo.
echo [build] OK: bin\tablegen.exe, bin\demo.exe
