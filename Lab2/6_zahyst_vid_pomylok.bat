@echo off
chcp 65001 >nul
cd /d "%~dp0"
bin\Release\Lab2.exe tests\bad_not_square.txt all
echo.
bin\Release\Lab2.exe tests\bad_symbols.txt all
echo.
bin\Release\Lab2.exe tests\test2.txt pair 9 1
echo.
bin\Release\Lab2.exe tests\nemaie_takoho.txt all
echo.
pause
