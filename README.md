# Паралельні та розподілені обчислення — лабораторні роботи №2–4

**Джамбов Роман Сергійович**, група БІКСд-25, КНУБА, кафедра кібербезпеки та комп'ютерної інженерії. **Варіант 3.**

| Папка | Робота | Технології |
|---|---|---|
| [Lab2](Lab2) | Алгоритм Флойда–Уоршелла: найкоротші шляхи для всіх і для пари вершин, граф варіанту 3 | C++17 |
| [Lab3](Lab3) | OpenMP: поліном (послідовно / паралельно) і паралельний Флойд–Уоршелл | C++17, OpenMP |
| [Lab4](Lab4) | MPI: поліном (послідовно / паралельно, Scatterv–Gatherv) | C++17, MS-MPI |

## Збірка
Visual Studio 2026 (MSVC v145), конфігурація **Release | x64**: відкрити `LabN/LabN.sln` → Build → Build Solution.
Для Lab4 потрібен [Microsoft MPI](https://github.com/microsoft/Microsoft-MPI/releases) (`msmpisetup.exe` + `msmpisdk.msi`).

## Запуск (з папки LabN, у cmd)
```
chcp 65001
Lab2:  bin\Release\Lab2.exe tests\test2.txt all
       bin\Release\Lab2.exe tests\test2.txt pair 7 6
       bin\Release\Lab2.exe graph tests\variant3_adjacency.txt
Lab3:  bin\Release\Lab3_Polynomial.exe 1000000 100 2 4
       bin\Release\Lab3_FloydOMP.exe tests\test2.txt all 2 4
       bin\Release\Lab3_FloydOMP.exe bench 1000 2 4
Lab4:  "C:\Program Files\Microsoft MPI\Bin\mpiexec.exe" -n 4 bin\Release\Lab4_MPI.exe 1000000 100
```
Також у кожній папці є готові `.bat`-сценарії та папка `screenshots` з результатами.

Тестові матриці відстаней (Додаток 2, тести 1–10) — у `tests/`; ∞ позначає відсутність ребра.
