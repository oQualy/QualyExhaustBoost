@echo off
setlocal
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
  if /i "%QUALY_LANG%"=="pt-BR" (
    echo Visual Studio C++ Build Tools nao encontrado. Instale Desenvolvimento para desktop com C++.
  ) else (
    echo Visual Studio C++ Build Tools not found. Install Desktop development with C++.
  )
  exit /b 1
)
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR exit /b 1
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
if not exist build mkdir build
lib /nologo /DEF:src\ViceHook.def /MACHINE:X64 /OUT:build\ViceHook.lib
if errorlevel 1 exit /b 1
if /i "%~1"=="dsp-only" goto dsp
cl /nologo /LD /O2 /W3 /std:c++20 /MT /EHa /Fo:build\ShiftPopBang.obj pops\ShiftPopBang.cpp /Fe:build\ShiftPopBang.asi /link /IMPLIB:build\ShiftPopBang.lib build\ViceHook.lib
if errorlevel 1 exit /b 1
if /i not "%~1"=="metal" exit /b 0
:dsp
  ml64 /nologo /c /Fo build\instance_bridge.obj dsp\instance_bridge.asm
  if errorlevel 1 exit /b 1
  cl /nologo /LD /O2 /W3 /std:c++17 /MT /EHsc /Fo:build\QualyDSP.obj dsp\plugin.cpp build\instance_bridge.obj /Fe:build\QualyDSP.asi /link /IMPLIB:build\QualyDSP.lib build\ViceHook.lib user32.lib
  if errorlevel 1 exit /b 1
exit /b 0
