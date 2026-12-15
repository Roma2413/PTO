// Лабораторна робота №3, завдання 1. Обчислення полінома: послідовно та паралельно (OpenMP).
// Джамбов Роман Сергійович, група БІКСд-25, варіант 3.
//
// Варіант 3:  C[i] = 0.75*B[i]*B[i] + 0.5*B[i] - 4.0 + (4.0*B[i]^2 - 1.0)*A[i] + 0.5
//
// Запуск:  Lab3_Polynomial.exe [N] [повторів] [потоки1] [потоки2] ...
//   N         — розмір масивів A і B (10000..1000000), за замовчуванням 1000000
//   повторів  — скільки разів повторити обчислення для точного заміру (1..10000), за замовч. 100
//   потоки    — кількості потоків для паралельної версії, за замовчуванням 2 і 4
//   Lab3_Polynomial.exe table  — таблиця замірів для N = 10000, 100000, 500000, 1000000
#include <omp.h>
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

// Сам поліном — одна формула, спільна для обох версій.
static inline double poly(double a, double b) {
    return 0.75 * b * b + 0.5 * b - 4.0 + (4.0 * b * b - 1.0) * a + 0.5;
}

// Послідовна версія: один потік проходить увесь масив.
static double computeSequential(const std::vector<double>& A, const std::vector<double>& B,
                                std::vector<double>& C) {
    const int n = (int)A.size();
    double sum = 0.0;
    for (int i = 0; i < n; ++i) {
        C[i] = poly(A[i], B[i]);
        sum += C[i];
    }
    return sum;  // сума всіх елементів C — контрольне значення
}

// Паралельна версія: OpenMP ділить індекси i між потоками,
// reduction(+:sum) — кожен потік рахує власну частину суми, потім вони складаються.
static double computeParallel(const std::vector<double>& A, const std::vector<double>& B,
                              std::vector<double>& C, int threads) {
    const int n = (int)A.size();
    double sum = 0.0;
#pragma omp parallel for num_threads(threads) schedule(static) reduction(+ : sum)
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

struct Measure { double seconds; double sum; };

static Measure runSeq(const std::vector<double>& A, const std::vector<double>& B, std::vector<double>& C, int reps) {
    double s = 0;
    double t0 = omp_get_wtime();
    for (int r = 0; r < reps; ++r) s = computeSequential(A, B, C);
    return {omp_get_wtime() - t0, s};
}
static Measure runPar(const std::vector<double>& A, const std::vector<double>& B, std::vector<double>& C, int reps, int th) {
    double s = 0;
    computeParallel(A, B, C, th);  // "прогрів": створення пулу потоків не входить у замір
    double t0 = omp_get_wtime();
    for (int r = 0; r < reps; ++r) s = computeParallel(A, B, C, th);
    return {omp_get_wtime() - t0, s};
}

static void fill(std::vector<double>& A, std::vector<double>& B) {
    std::mt19937_64 gen(2025);                              // фіксоване зерно — однакові дані при кожному запуску
    std::uniform_real_distribution<double> d(-10.0, 10.0);  // випадкові числа з плаваючою точкою
    for (size_t i = 0; i < A.size(); ++i) { A[i] = d(gen); B[i] = d(gen); }
}

static void table(int reps, const std::vector<int>& threads) {
    std::vector<int> sizes = {10000, 100000, 500000, 1000000};
    std::cout << "Таблиця замірів (час на " << reps << " повторів, мс)\n";
    // setw рахує байти, а кирилиця в UTF-8 займає 2 байти на літеру — тому вирівнюємо вручну
    auto pad = [](const std::string& s, int width) {
        int letters = 0;
        for (unsigned char ch : s) if ((ch & 0xC0) != 0x80) ++letters;  // рахуємо символи, а не байти
        return std::string(width > letters ? width - letters : 1, ' ') + s;
    };
    std::cout << pad("N", 10) << pad("Послідовно", 14);
    for (int t : threads) std::cout << pad(std::to_string(t) + " пот.", 12) << pad("приск.", 10);
    std::cout << "\n";
    for (int n : sizes) {
        std::vector<double> A(n), B(n), C(n);
        fill(A, B);
        Measure s = runSeq(A, B, C, reps);
        std::cout << std::setw(10) << n << std::setw(14) << std::fixed << std::setprecision(2) << s.seconds * 1000;
        for (int t : threads) {
            Measure p = runPar(A, B, C, reps, t);
            std::cout << std::setw(12) << p.seconds * 1000 << std::setw(9) << s.seconds / p.seconds << "x";
        }
        std::cout << "\n";
    }
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    long long N = 1000000, reps = 100;
    std::vector<int> threads;
    int maxThreads = omp_get_num_procs();

    std::cout << "=== ЛР3, завдання 1: поліном (варіант 3), OpenMP ===\n";
    std::cout << "C[i] = 0.75*B[i]^2 + 0.5*B[i] - 4.0 + (4.0*B[i]^2 - 1.0)*A[i] + 0.5\n";
    std::cout << "Логічних процесорів на комп'ютері: " << maxThreads << "\n\n";

    if (argc >= 2 && std::string(argv[1]) == "table") {
        std::vector<int> th = {2, 4};
        if (maxThreads > 4) th.push_back(maxThreads);
        table(100, th);
        return 0;
    }

    // ---- перевірка параметрів (захист від некоректного вводу) ----
    if (argc >= 2 && !parseInt(argv[1], 10000, 1000000, N)) {
        std::cerr << "ПОМИЛКА: N має бути цілим числом від 10000 до 1000000, отримано \"" << argv[1] << "\"\n";
        return 1;
    }
    if (argc >= 3 && !parseInt(argv[2], 1, 10000, reps)) {
        std::cerr << "ПОМИЛКА: кількість повторів має бути від 1 до 10000\n";
        return 1;
    }
    for (int i = 3; i < argc; ++i) {
        long long t;
        if (!parseInt(argv[i], 1, 256, t)) {
            std::cerr << "ПОМИЛКА: кількість потоків має бути від 1 до 256, отримано \"" << argv[i] << "\"\n";
            return 1;
        }
        threads.push_back((int)t);
    }
    if (threads.empty()) threads = {2, 4};

    std::vector<double> A((size_t)N), B((size_t)N), Cs((size_t)N), Cp((size_t)N);
    fill(A, B);
    std::cout << "N = " << N << ", повторів = " << reps << "\n";
    std::cout << "Приклад: A[0]=" << A[0] << "  B[0]=" << B[0] << "  C[0]=" << poly(A[0], B[0]) << "\n\n";

    Measure s = runSeq(A, B, Cs, (int)reps);
    std::cout << std::fixed << std::setprecision(4);
    std::cout << "Послідовна версія:       час = " << s.seconds * 1000 << " мс,  сума C = " << s.sum << "\n";

    for (int t : threads) {
        Measure p = runPar(A, B, Cp, (int)reps, t);
        double maxDiff = 0;
        for (long long i = 0; i < N; ++i) maxDiff = std::max(maxDiff, std::fabs(Cs[i] - Cp[i]));
        std::cout << "Паралельна (" << std::setw(2) << t << " потоків): час = " << p.seconds * 1000
                  << " мс,  сума C = " << p.sum << ",  прискорення = " << std::setprecision(2)
                  << s.seconds / p.seconds << "x,  ефективність = " << s.seconds / p.seconds / t * 100
                  << "%,  макс. розбіжність = " << std::scientific << maxDiff << std::fixed << std::setprecision(4)
                  << "\n";
    }
    return 0;
}
