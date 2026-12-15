@echo off
chcp 65001 >nul
cd /d "%~dp0"
bin\Release\Lab2.exe tests\test2.txt pair 7 6
echo.
bin\Release\Lab2.exe tests\test3.txt pair 1 4
echo.
bin\Release\Lab2.exe tests\test8.txt pair 2 1
echo.
bin\Release\Lab2.exe tests\test1.txt pair 2 3
echo.
pause
