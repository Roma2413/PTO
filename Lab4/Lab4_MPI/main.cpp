// Лабораторна робота №4. Обчислення полінома: послідовно та паралельно (MPI).
// Джамбов Роман Сергійович, група БІКСд-25, варіант 3.
//
// Варіант 3:  C[i] = 0.62*B[i]*B[i] + 0.45*B[i] - 3.6 + (3.2*B[i]^2 - 0.9)*A[i] + 0.35
//
// Запуск (з термінала, у папці Lab4):
//   mpiexec -n 1 bin\Release\Lab4_MPI.exe [N] [повторів]   — 1 процес
//   mpiexec -n 2 bin\Release\Lab4_MPI.exe [N] [повторів]   — 2 процеси
//   mpiexec -n 4 bin\Release\Lab4_MPI.exe [N] [повторів]   — 4 процеси
//   N: 10000..1000000 (за замовч. 1000000), повторів: 1..10000 (за замовч. 100)
//
// Схема роботи:
//   1) процес 0 (root) генерує масиви A і B та рахує ПОСЛІДОВНУ версію (еталон часу);
//   2) MPI_Bcast   — усі процеси дізнаються N і кількість повторів;
//   3) MPI_Scatterv — root роздає кожному процесу його шматок A і B;
//   4) кожен процес рахує поліном на своєму шматку (повторів разів);
//   5) MPI_Reduce  — сума часткових сум C збирається в root;
//   6) MPI_Gatherv — root збирає повний масив C і звіряє з послідовним результатом.
#include <mpi.h>
#include <vector>
#include <random>
#include <iostream>
#include <iomanip>
#include <string>
#include <cmath>
#include <algorithm>
#ifdef _WIN32
#define NOMINMAX  // інакше windows.h визначає макроси min/max, які ламають std::max
#include <windows.h>
#endif

static inline double poly(double a, double b) {
    return 0.62 * b * b + 0.45 * b - 3.6 + (3.2 * b * b - 0.9) * a + 0.35;
}

// Обчислення полінома на масиві (використовується і послідовно, і кожним процесом).
static double compute(const double* A, const double* B, double* C, int n) {
    double sum = 0.0;
    for (int i = 0; i < n; ++i) {
        C[i] = poly(A[i], B[i]);
        sum += C[i];
    }
    return sum;
}

static bool parseInt(const char* s, long long lo, long long hi, long long& out) {
    try {
        size_t pos = 0;
        long long v = std::stoll(s, &pos);
        if (pos != std::string(s).size() || v < lo || v > hi) return false;
        out = v;
        return true;
    } catch (...) { return false; }
}

int main(int argc, char* argv[]) {
    MPI_Init(&argc, &argv);
    int rank = 0, size = 1;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);  // номер цього процесу
    MPI_Comm_size(MPI_COMM_WORLD, &size);  // скільки всього процесів
#ifdef _WIN32
    if (rank == 0) SetConsoleOutputCP(CP_UTF8);
#endif

    // ---- 1. root перевіряє параметри (захист від некоректного вводу) ----
    long long params[2] = {1000000, 100};  // N, повторів
    int ok = 1;
    if (rank == 0) {
        if (argc >= 2 && !parseInt(argv[1], 10000, 1000000, params[0])) {
            std::cerr << "ПОМИЛКА: N має бути цілим числом від 10000 до 1000000, отримано \"" << argv[1] << "\"\n";
            ok = 0;
        } else if (argc >= 3 && !parseInt(argv[2], 1, 10000, params[1])) {
            std::cerr << "ПОМИЛКА: кількість повторів має бути від 1 до 10000, отримано \"" << argv[2] << "\"\n";
            ok = 0;
        }
    }
    MPI_Bcast(&ok, 1, MPI_INT, 0, MPI_COMM_WORLD);  // усі дізнаються, чи можна продовжувати
    if (!ok) { MPI_Finalize(); return 0; }  // коректне завершення всіх процесів після помилки вводу
    MPI_Bcast(params, 2, MPI_LONG_LONG, 0, MPI_COMM_WORLD);
    const int N = (int)params[0];
    const int reps = (int)params[1];

    // ---- 2. root генерує дані і рахує послідовну версію ----
    std::vector<double> A, B, Cseq, Cpar;
    double seqTime = 0, seqSum = 0;
    if (rank == 0) {
        A.resize(N); B.resize(N); Cseq.resize(N); Cpar.resize(N);
        std::mt19937_64 gen(2025);
        std::uniform_real_distribution<double> d(-10.0, 10.0);
        for (int i = 0; i < N; ++i) { A[i] = d(gen); B[i] = d(gen); }

        std::cout << "=== ЛР4: поліном (варіант 3), MPI ===\n";
        std::cout << "C[i] = 0.62*B[i]^2 + 0.45*B[i] - 3.6 + (3.2*B[i]^2 - 0.9)*A[i] + 0.35\n";
        std::cout << "N = " << N << ", повторів = " << reps << ", процесів MPI = " << size << "\n\n";

        double t0 = MPI_Wtime();
        for (int r = 0; r < reps; ++r) seqSum = compute(A.data(), B.data(), Cseq.data(), N);
        seqTime = MPI_Wtime() - t0;
    }

    // ---- 3. розподіл даних: кожен процес отримує N/size елементів (залишок — першим процесам) ----
    std::vector<int> counts(size), displs(size);
    for (int p = 0, off = 0; p < size; ++p) {
        counts[p] = N / size + (p < N % size ? 1 : 0);
        displs[p] = off;
        off += counts[p];
    }
    const int localN = counts[rank];
    std::vector<double> a(localN), b(localN), c(localN);

    MPI_Barrier(MPI_COMM_WORLD);        // усі стартують одночасно
    double tStart = MPI_Wtime();         // загальний час паралельної версії (з пересиланням)
    MPI_Scatterv(rank == 0 ? A.data() : nullptr, counts.data(), displs.data(), MPI_DOUBLE,
                 a.data(), localN, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    MPI_Scatterv(rank == 0 ? B.data() : nullptr, counts.data(), displs.data(), MPI_DOUBLE,
                 b.data(), localN, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    // ---- 4. кожен процес рахує свою частину ----
    double tc = MPI_Wtime();
    double localSum = 0;
    for (int r = 0; r < reps; ++r) localSum = compute(a.data(), b.data(), c.data(), localN);
    double computeTime = MPI_Wtime() - tc;

    // ---- 5-6. збір результатів ----
    double parSum = 0;
    MPI_Reduce(&localSum, &parSum, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
    MPI_Gatherv(c.data(), localN, MPI_DOUBLE, rank == 0 ? Cpar.data() : nullptr, counts.data(), displs.data(),
                MPI_DOUBLE, 0, MPI_COMM_WORLD);
    double parTime = MPI_Wtime() - tStart;

    // час обчислень кожного процесу — у root для виводу
    std::vector<double> times(size);
    MPI_Gather(&computeTime, 1, MPI_DOUBLE, times.data(), 1, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        double maxDiff = 0;
        for (int i = 0; i < N; ++i) maxDiff = std::max(maxDiff, std::fabs(Cseq[i] - Cpar[i]));
        std::cout << std::fixed << std::setprecision(4);
        std::cout << "Послідовна версія:  час = " << seqTime * 1000 << " мс,  сума C = " << seqSum << "\n";
        std::cout << "Паралельна (MPI, " << size << " проц.):\n";
        for (int p = 0; p < size; ++p)
            std::cout << "   процес " << p << ": елементів " << counts[p] << ", час обчислень = " << times[p] * 1000
                      << " мс\n";
        std::cout << "   загальний час (з розсиланням і збором даних) = " << parTime * 1000 << " мс\n";
        std::cout << "   сума C = " << parSum << ",  макс. розбіжність з послідовною = " << std::scientific << maxDiff
                  << std::fixed << "\n";
        std::cout << std::setprecision(2) << "Прискорення = " << seqTime / parTime << "x,  ефективність = "
                  << seqTime / parTime / size * 100 << "%\n";
        // короткий підсумок одним рядком (латиницею) — для автоматичної таблиці 4_tablycia_vsi_N.bat
        std::cout << "SUMMARY N=" << N << " P=" << size << " seq_ms=" << seqTime * 1000 << " mpi_ms=" << parTime * 1000
                  << " speedup=" << seqTime / parTime << "\n";
    }
    MPI_Finalize();
    return 0;
}
