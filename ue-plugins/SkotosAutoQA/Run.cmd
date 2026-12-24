@echo off
setlocal
cd /d "%~dp0"
if "%~1"=="" (
  Runner\AutoQA.exe settings.json
) else (
  Runner\AutoQA.exe "%~1"
)
exit /b %errorlevel%
