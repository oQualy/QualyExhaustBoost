@echo off
setlocal
title Qualy Exhaust Boost 1.3
if /i "%~1"=="--manual" title Qualy Exhaust Boost 1.3 - Manual
cd /d "%~dp0"
if exist "%~dp0Data\Runtime\python.exe" (
  "%~dp0Data\Runtime\python.exe" "%~dp0Data\installer.py" %*
  goto end
)
if exist "%~dp0Data\Prebuilt" (
  echo Incomplete installer / Instalador incompleto. Extract the full ZIP.
  goto end
)
where py >nul 2>&1
if not errorlevel 1 (
  py -3 "%~dp0Data\installer.py" %*
  goto end
)
where python >nul 2>&1
if not errorlevel 1 (
  python "%~dp0Data\installer.py" %*
  goto end
)
set "QUALY_LANG=en"
for /f "usebackq delims=" %%L in (`powershell -NoProfile -Command "(Get-UICulture).Name" 2^>nul`) do set "QUALY_LANG=%%L"
if /i "%QUALY_LANG%"=="pt-BR" (
  echo Python 3 nao encontrado. Instale o Python 3 para Windows.
) else (
  echo Python 3 not found. Install Python 3 for Windows.
)
:end
pause

