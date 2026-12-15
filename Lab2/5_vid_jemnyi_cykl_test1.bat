@echo off
chcp 65001 >nul
cd /d "%~dp0"
bin\Release\Lab2.exe tests\test1.txt all
echo.
pause
