@echo off
chcp 65001 >nul
cd /d "%~dp0"
bin\Release\Lab2.exe graph tests\variant3_adjacency.txt
echo.
pause
