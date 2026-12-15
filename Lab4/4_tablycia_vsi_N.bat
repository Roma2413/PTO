@echo off
chcp 65001 >nul
cd /d "%~dp0"
set MPIEXEC="C:\Program Files\Microsoft MPI\Bin\mpiexec.exe"
echo Tablycia zamiriv: N, kilkist procesiv P, chas poslidovnoi ta MPI versii (ms), pryskorennia
for %%N in (10000 100000 500000 1000000) do (
  for %%P in (1 2 4) do (
    %MPIEXEC% -n %%P bin\Release\Lab4_MPI.exe %%N 100 | findstr SUMMARY
  )
)
echo.
pause
