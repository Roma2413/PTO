@echo off
chcp 65001 >nul
cd /d "%~dp0"
bin\Release\Lab3_FloydOMP.exe tests\test3.txt pair 1 4 2 4
echo.
pause
