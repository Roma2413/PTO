@echo off
chcp 65001 >nul
cd /d "%~dp0"
bin\Release\Lab3_Polynomial.exe table
echo.
pause
