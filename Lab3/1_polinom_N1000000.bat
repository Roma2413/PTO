@echo off
chcp 65001 >nul
cd /d "%~dp0"
bin\Release\Lab3_Polynomial.exe 1000000 100 2 4
echo.
pause
