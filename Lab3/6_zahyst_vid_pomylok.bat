@echo off
chcp 65001 >nul
cd /d "%~dp0"
bin\Release\Lab3_Polynomial.exe 500
bin\Release\Lab3_Polynomial.exe 100000 10 abc
bin\Release\Lab3_FloydOMP.exe tests\bad_symbols.txt all
bin\Release\Lab3_FloydOMP.exe tests\test2.txt pair 0 3
bin\Release\Lab3_FloydOMP.exe bench 99999
echo.
pause
