@echo off
chcp 65001 >nul
cd /d "%~dp0"
set MPIEXEC="C:\Program Files\Microsoft MPI\Bin\mpiexec.exe"
%MPIEXEC% -n 2 bin\Release\Lab4_MPI.exe 50
%MPIEXEC% -n 2 bin\Release\Lab4_MPI.exe abc
%MPIEXEC% -n 2 bin\Release\Lab4_MPI.exe 100000 0
echo.
pause
