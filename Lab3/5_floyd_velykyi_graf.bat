@echo off
chcp 65001 >nul
cd /d "%~dp0"
bin\Release\Lab3_FloydOMP.exe bench 1000 2 4
echo.
pause
