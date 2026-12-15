@echo off
chcp 65001 >nul
cd /d "%~dp0"
set MPIEXEC="C:\Program Files\Microsoft MPI\Bin\mpiexec.exe"
%MPIEXEC% -n 4 bin\Release\Lab4_MPI.exe 1000000 100
echo.
pause
