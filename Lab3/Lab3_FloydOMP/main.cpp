// Лабораторна робота №3, завдання 2. Паралельний алгоритм Флойда–Уоршелла (OpenMP).
// Джамбов Роман Сергійович, група БІКСд-25, варіант 3.
//
// Запуск:
//   Lab3_FloydOMP.exe                              — інтерактивне меню
//   Lab3_FloydOMP.exe <файл> all  [p1 p2 ...]       — усі вершини: дві матриці + заміри часу
//   Lab3_FloydOMP.exe <файл> pair <u> <v> [p1 ...]  — шлях для пари вершин + заміри часу
//   Lab3_FloydOMP.exe bench <n> [p1 p2 ...]         — великий випадковий граф з n вершин (порівняння часу)
//   p1, p2 — кількості потоків (за замовчуванням 2 і 4)
#include "floyd_core.h"
#include <omp.h>
#include <random>
#ifdef _WIN32
#define NOMINMAX  // інакше windows.h визначає макроси min/max, які ламають std::max
#include <windows.h>
#endif

using namespace fw;

// Заміри для паралельного запуску.
struct ParTiming {
    double total = 0;                 // загальний час виконання паралельної частини
    std::vector<double> threadTotal;  // час "життя" кожного потоку в паралельній області
    std::vector<double> threadBusy;   // час, коли потік реально рахував (без очікування на бар'єрі)
    std::vector<int> rowsDone;        // скільки рядків i обробив потік за весь алгоритм
};

// Паралельний Флойд–Уоршелл.
// Зовнішній цикл по k — послідовний (крок k залежить від результату кроку k-1).
// Цикл по i ділиться між потоками: кожен потік оновлює свої рядки матриці.
// Перед кожним k рядок k і стовпець k копіюються — так жоден потік не читає дані, які інший саме змінює.
static Result floydParallel(const Matrix& w, int threads, ParTiming& t) {
    Result r = init(w);
    const int n = (int)w.size();
    t.threadTotal.assign(threads, 0);
    t.threadBusy.assign(threads, 0);
    t.rowsDone.assign(threads, 0);
    std::vector<long long> rowK(n), colK(n);
    std::vector<int> nextColK(n);

    double start = omp_get_wtime();
#pragma omp parallel num_threads(threads)
    {
        const int tid = omp_get_thread_num();
        double t0 = omp_get_wtime();
        double busy = 0;
        int rows = 0;
        for (int k = 0; k < n; ++k) {
#pragma omp single
            {   // один потік робить знімок рядка і стовпця k
                for (int j = 0; j < n; ++j) { rowK[j] = r.dist[k][j]; colK[j] = r.dist[j][k]; nextColK[j] = r.next[j][k]; }
            }   // неявний бар'єр: усі чекають, поки знімок готовий
            double s = omp_get_wtime();
#pragma omp for schedule(static) nowait
            for (int i = 0; i < n; ++i) {
                ++rows;
                const long long dik = colK[i];
                if (dik >= INF) continue;
                std::vector<long long>& di = r.dist[i];
                std::vector<int>& ni = r.next[i];
                for (int j = 0; j < n; ++j) {
                    const long long dkj = rowK[j];
                    if (dkj >= INF) continue;
                    const long long via = dik + dkj;
                    if (via < di[j]) { di[j] = via; ni[j] = nextColK[i]; }
                }
            }
            busy += omp_get_wtime() - s;
#pragma omp barrier
        }
        t.threadTotal[tid] = omp_get_wtime() - t0;
        t.threadBusy[tid] = busy;
        t.rowsDone[tid] = rows;
    }
    t.total = omp_get_wtime() - start;
    markNegativeCycles(r);
    return r;
}

static double timeSequential(const Matrix& w, Result& out) {
    double t0 = omp_get_wtime();
    out = floydSequential(w);
    return omp_get_wtime() - t0;
}

static bool sameResult(const Result& a, const Result& b) { return a.dist == b.dist; }

static void printTiming(double seqTime, int p, const ParTiming& t, bool equal) {
    std::cout << std::fixed << std::setprecision(4);
    std::cout << "  Паралельна версія, потоків: " << p << "\n";
    for (int i = 0; i < p; ++i)
        std::cout << "    потік " << i << ": час роботи = " << t.threadTotal[i] * 1000 << " мс"
                  << " (з них обчислення " << t.threadBusy[i] * 1000 << " мс), оновлень рядків (за всі k): "
                  << t.rowsDone[i] << "\n";
    std::cout << "    загальний час = " << t.total * 1000 << " мс,  прискорення = " << std::setprecision(2)
              << seqTime / t.total << "x,  результат " << (equal ? "збігається" : "НЕ збігається")
              << " з послідовним\n";
}

static void runFile(const Matrix& w, bool pairMode, int u, int v, const std::vector<int>& threads) {
    printMatrix(w, "Вхідна матриця відстаней:");
    Result seq;
    double ts = timeSequential(w, seq);
    std::cout << "\n";
    if (pairMode) {
        printPair(seq, u, v);
        if (seq.hasNegativeCycle) std::cout << "(Примітка: у графі є від'ємний цикл.)\n";
    } else {
        printMatrix(seq.dist, "Матриця мінімальних відстаней D:");
        std::cout << "\n";
        printNextMatrix(seq.next, "Матриця найкоротших шляхів P (наступна вершина на шляху i -> j):");
        if (seq.hasNegativeCycle) std::cout << "УВАГА: є від'ємний цикл, -\xE2\x88\x9E — найкоротшого шляху не існує.\n";
    }
    std::cout << "\nЗаміри часу:\n";
    std::cout << std::fixed << std::setprecision(4) << "  Послідовна версія: час основного потоку = " << ts * 1000 << " мс\n";
    for (int p : threads) {
        ParTiming t;
        Result par = floydParallel(w, p, t);
        printTiming(ts, p, t, sameResult(seq, par));
    }
}

static Matrix randomGraph(int n) {
    std::mt19937 gen(7);
    std::uniform_int_distribution<int> wgt(1, 100), chance(1, 100);
    Matrix m(n, std::vector<long long>(n, INF));
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            m[i][j] = (i == j) ? 0 : (chance(gen) <= 30 ? wgt(gen) : INF);  // ~30% ребер
    return m;
}

static void bench(int n, const std::vector<int>& threads) {
    std::cout << "Випадковий граф: " << n << " вершин, ~30% ребер, ваги 1..100\n";
    Matrix w = randomGraph(n);
    Result seq;
    double ts = timeSequential(w, seq);
    std::cout << std::fixed << std::setprecision(2) << "  Послідовна версія: час основного потоку = " << ts * 1000 << " мс\n";
    for (int p : threads) {
        ParTiming t;
        Result par = floydParallel(w, p, t);
        printTiming(ts, p, t, sameResult(seq, par));
    }
}

static int readInt(const std::string& prompt, int lo, int hi) {
    while (true) {
        std::cout << prompt;
        std::string s;
        if (!std::getline(std::cin, s)) std::exit(0);
        std::istringstream ss(s);
        long long v; std::string extra;
        if (ss >> v && !(ss >> extra) && v >= lo && v <= hi) return (int)v;
        std::cout << "  Помилка: введіть ціле число від " << lo << " до " << hi << ".\n";
    }
}

static void interactive() {
    Matrix w; bool loaded = false;
    int maxP = omp_get_num_procs();
    while (true) {
        std::cout << "\n===== Паралельний Флойд–Уоршелл (OpenMP) =====\n"
                  << "1 - Завантажити матрицю з файлу\n2 - Ввести матрицю з клавіатури\n"
                  << "3 - Усі вершини (дві матриці + заміри)\n4 - Пара вершин (+ заміри)\n"
                  << "5 - Тест швидкодії на великому графі\n0 - Вихід\n";
        int c = readInt("Ваш вибір: ", 0, 5);
        try {
            if (c == 0) return;
            if (c == 1) {
                std::cout << "Шлях до файлу: "; std::string p; std::getline(std::cin, p);
                w = readMatrixFromFile(p); loaded = true;
                std::cout << "Завантажено " << w.size() << "x" << w.size() << ".\n";
            } else if (c == 2) {
                int n = readInt("Кількість вершин (1..20): ", 1, 20);
                std::cout << "Введіть " << n << " рядків (INF — немає ребра):\n";
                std::vector<std::string> lines;
                for (int i = 0; i < n; ++i) { std::string l; std::getline(std::cin, l); lines.push_back(l); }
                w = parseMatrix(lines); loaded = true;
            } else if (c == 5) {
                int n = readInt("Кількість вершин (10..3000): ", 10, 3000);
                int p1 = readInt("Потоків у 1-му варіанті (1.." + std::to_string(maxP) + "): ", 1, maxP);
                int p2 = readInt("Потоків у 2-му варіанті (1.." + std::to_string(maxP) + "): ", 1, maxP);
                bench(n, {p1, p2});
            } else if (!loaded) {
                std::cout << "Спочатку завантажте матрицю (пункт 1 або 2).\n";
            } else {
                int p1 = readInt("Потоків у 1-му варіанті (1.." + std::to_string(maxP) + "): ", 1, maxP);
                int p2 = readInt("Потоків у 2-му варіанті (1.." + std::to_string(maxP) + "): ", 1, maxP);
                if (c == 3) runFile(w, false, 0, 0, {p1, p2});
                else {
                    int n = (int)w.size();
                    int u = readInt("Звідки (1.." + std::to_string(n) + "): ", 1, n);
                    int v = readInt("Куди (1.." + std::to_string(n) + "): ", 1, n);
                    runFile(w, true, u - 1, v - 1, {p1, p2});
                }
            }
        } catch (const std::exception& e) { std::cout << "ПОМИЛКА: " << e.what() << "\n"; }
    }
}

// Розбір списку потоків з аргументів, починаючи з позиції from.
static bool parseThreads(int argc, char* argv[], int from, std::vector<int>& th) {
    for (int i = from; i < argc; ++i) {
        try {
            size_t pos; int v = std::stoi(argv[i], &pos);
            if (pos != std::string(argv[i]).size() || v < 1 || v > 256) return false;
            th.push_back(v);
        } catch (...) { return false; }
    }
    if (th.empty()) th = {2, 4};
    return true;
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    std::cout << "Логічних процесорів: " << omp_get_num_procs() << "\n";
    try {
        if (argc == 1) { interactive(); return 0; }
        std::string a1 = argv[1];
        std::vector<int> th;
        if (a1 == "bench") {
            int n = 0;
            try { n = (argc >= 3) ? std::stoi(argv[2]) : 0; } catch (...) {}
            if (n < 10 || n > 3000) { std::cerr << "ПОМИЛКА: n має бути від 10 до 3000\n"; return 1; }
            if (!parseThreads(argc, argv, 3, th)) { std::cerr << "ПОМИЛКА: некоректна кількість потоків\n"; return 1; }
            bench(n, th);
            return 0;
        }
        Matrix w = readMatrixFromFile(a1);
        std::cout << "Файл: " << a1 << "\n";
        if (argc >= 3 && std::string(argv[2]) == "all") {
            if (!parseThreads(argc, argv, 3, th)) { std::cerr << "ПОМИЛКА: некоректна кількість потоків\n"; return 1; }
            std::cout << "Режим: усі вершини\n\n";
            runFile(w, false, 0, 0, th);
        } else if (argc >= 5 && std::string(argv[2]) == "pair") {
            int n = (int)w.size(), u = 0, v = 0;
            try { u = std::stoi(argv[3]); v = std::stoi(argv[4]); } catch (...) {}
            if (u < 1 || u > n || v < 1 || v > n) { std::cerr << "ПОМИЛКА: вершини мають бути від 1 до " << n << "\n"; return 1; }
            if (!parseThreads(argc, argv, 5, th)) { std::cerr << "ПОМИЛКА: некоректна кількість потоків\n"; return 1; }
            std::cout << "Режим: пара вершин " << u << " -> " << v << "\n\n";
            runFile(w, true, u - 1, v - 1, th);
        } else {
            std::cerr << "Використання: Lab3_FloydOMP.exe <файл> all [потоки...] | <файл> pair u v [потоки...] | bench n [потоки...]\n";
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "ПОМИЛКА: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
