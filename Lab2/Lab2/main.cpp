// Лабораторна робота №2. Алгоритм Флойда–Уоршелла (послідовна версія).
// Джамбов Роман Сергійович, група БІКСд-25, варіант 3.
//
// Запуск:
//   Lab2.exe                           — інтерактивне меню
//   Lab2.exe <файл> all                — режим "усі вершини": матриці відстаней і шляхів
//   Lab2.exe <файл> paths              — те саме + список усіх шляхів
//   Lab2.exe <файл> pair <u> <v>       — режим "пара вершин": шлях u -> v
//   Lab2.exe graph <файл_суміжності>   — завдання 1: побудова графа за матрицею суміжності
#include "floyd_core.h"
#ifdef _WIN32
#define NOMINMAX  // інакше windows.h визначає макроси min/max, які ламають std::max
#include <windows.h>
#endif

using namespace fw;

static void setupConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

// Безпечне читання цілого числа з клавіатури в межах [lo, hi]. Повторює запит, поки не введуть коректно.
static int readInt(const std::string& prompt, int lo, int hi) {
    while (true) {
        std::cout << prompt;
        std::string s;
        if (!std::getline(std::cin, s)) { std::cout << "\nВведення завершено.\n"; std::exit(0); }
        std::istringstream ss(s);
        long long v;
        std::string extra;
        if (ss >> v && !(ss >> extra) && v >= lo && v <= hi) return (int)v;
        std::cout << "  Помилка: введіть ціле число від " << lo << " до " << hi << ".\n";
    }
}

// Завдання 1: граф за матрицею суміжності (орієнтований, 1 = є дуга i -> j).
static int showGraph(const std::string& file) {
    std::ifstream in(file);
    if (!in) { std::cerr << "Не вдалося відкрити файл: " << file << "\n"; return 1; }
    std::vector<std::vector<int>> a;
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream ss(line);
        std::vector<int> row;
        std::string t;
        while (ss >> t) {
            if (t != "0" && t != "1") { std::cerr << "У матриці суміжності допустимі лише 0 і 1, знайдено: " << t << "\n"; return 1; }
            row.push_back(t == "1");
        }
        if (!row.empty()) a.push_back(row);
    }
    size_t n = a.size();
    for (auto& r : a) if (r.size() != n) { std::cerr << "Матриця суміжності не квадратна.\n"; return 1; }
    std::cout << "=== Завдання 1. Граф за матрицею суміжності (варіант 3) ===\n";
    std::cout << "Матриця суміжності (" << n << "x" << n << "):\n";
    for (size_t i = 0; i < n; ++i) {
        std::cout << "  ";
        for (size_t j = 0; j < n; ++j) std::cout << a[i][j] << ' ';
        std::cout << "\n";
    }
    bool symmetric = true;
    for (size_t i = 0; i < n; ++i) for (size_t j = 0; j < n; ++j) if (a[i][j] != a[j][i]) symmetric = false;
    std::cout << "Тип графа: " << (symmetric ? "неорієнтований" : "орієнтований (матриця несиметрична)") << "\n";
    int edges = 0;
    std::cout << "Список суміжності (дуги i -> j):\n";
    for (size_t i = 0; i < n; ++i) {
        std::cout << "  " << i + 1 << ": ";
        bool any = false;
        for (size_t j = 0; j < n; ++j) if (a[i][j]) { std::cout << j + 1 << ' '; any = true; ++edges; }
        if (!any) std::cout << "(немає вихідних дуг)";
        std::cout << "\n";
    }
    std::cout << "Кількість дуг: " << edges << "\n";
    std::cout << "Степені вершин (вихідний / вхідний):\n";
    for (size_t i = 0; i < n; ++i) {
        int out = 0, inn = 0;
        for (size_t j = 0; j < n; ++j) { out += a[i][j]; inn += a[j][i]; }
        std::cout << "  вершина " << i + 1 << ": " << out << " / " << inn << "\n";
    }
    return 0;
}

static void runAll(const Matrix& w, bool listPaths) {
    printMatrix(w, "Вхідна матриця відстаней:");
    Result r = floydSequential(w);
    std::cout << "\n";
    printMatrix(r.dist, "Матриця мінімальних відстаней D:");
    std::cout << "\n";
    printNextMatrix(r.next, "Матриця найкоротших шляхів P (наступна вершина на шляху i -> j):");
    if (r.hasNegativeCycle)
        std::cout << "\nУВАГА: у графі є від'ємний цикл. Для пар, позначених -\xE2\x88\x9E, найкоротшого шляху не існує.\n";
    if (!listPaths) return;
    std::cout << "\nУсі найкоротші шляхи:\n";
    int n = (int)w.size();
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            if (i != j) { std::cout << "  "; printPair(r, i, j); }
}

static void runPair(const Matrix& w, int u, int v) {
    printMatrix(w, "Вхідна матриця відстаней:");
    Result r = floydSequential(w);
    std::cout << "\n";
    printPair(r, u, v);
    if (r.hasNegativeCycle) std::cout << "(Примітка: у графі є від'ємний цикл.)\n";
}

static void interactive() {
    Matrix w;
    bool loaded = false;
    while (true) {
        std::cout << "\n===== Флойд–Уоршелл: головне меню =====\n"
                  << "1 - Завантажити матрицю відстаней з файлу\n"
                  << "2 - Ввести матрицю з клавіатури\n"
                  << "3 - Пошук шляхів для ВСІХ вершин (дві матриці)\n"
                  << "4 - Пошук шляху для ПАРИ вершин\n"
                  << "5 - Завдання 1: граф варіанту з файлу суміжності\n"
                  << "0 - Вихід\n";
        int c = readInt("Ваш вибір: ", 0, 5);
        try {
            if (c == 0) return;
            if (c == 1) {
                std::cout << "Шлях до файлу (наприклад tests\\test2.txt): ";
                std::string p; std::getline(std::cin, p);
                w = readMatrixFromFile(p); loaded = true;
                std::cout << "Завантажено матрицю " << w.size() << "x" << w.size() << ".\n";
            } else if (c == 2) {
                int n = readInt("Кількість вершин n (1..20): ", 1, 20);
                std::cout << "Введіть " << n << " рядків по " << n << " значень (INF — немає ребра):\n";
                std::vector<std::string> lines;
                for (int i = 0; i < n; ++i) {
                    std::string l; std::getline(std::cin, l); lines.push_back(l);
                }
                w = parseMatrix(lines); loaded = true;
                std::cout << "Матрицю прийнято.\n";
            } else if (c == 5) {
                std::cout << "Шлях до файлу суміжності: ";
                std::string p; std::getline(std::cin, p);
                showGraph(p);
            } else if (!loaded) {
                std::cout << "Спочатку завантажте або введіть матрицю (пункт 1 або 2).\n";
            } else if (c == 3) {
                runAll(w, true);
            } else if (c == 4) {
                int n = (int)w.size();
                int u = readInt("Початкова вершина (1.." + std::to_string(n) + "): ", 1, n);
                int v = readInt("Кінцева вершина (1.." + std::to_string(n) + "): ", 1, n);
                runPair(w, u - 1, v - 1);
            }
        } catch (const std::exception& e) {
            std::cout << "ПОМИЛКА: " << e.what() << "\n";
        }
    }
}

int main(int argc, char* argv[]) {
    setupConsole();
    try {
        if (argc == 1) { interactive(); return 0; }
        std::string a1 = argv[1];
        if (a1 == "graph" && argc == 3) return showGraph(argv[2]);
        Matrix w = readMatrixFromFile(a1);
        std::cout << "Файл: " << a1 << "\n";
        if (argc == 3 && (std::string(argv[2]) == "all" || std::string(argv[2]) == "paths")) {
            std::cout << "Режим: пошук шляхів для всіх вершин\n\n";
            runAll(w, std::string(argv[2]) == "paths");
        } else if (argc == 5 && std::string(argv[2]) == "pair") {
            int n = (int)w.size();
            int u = 0, v = 0;
            try { u = std::stoi(argv[3]); v = std::stoi(argv[4]); } catch (...) { u = v = 0; }
            if (u < 1 || u > n || v < 1 || v > n) {
                std::cerr << "ПОМИЛКА: номери вершин мають бути від 1 до " << n << ".\n";
                return 1;
            }
            std::cout << "Режим: пошук шляху для пари вершин " << u << " -> " << v << "\n\n";
            runPair(w, u - 1, v - 1);
        } else {
            std::cerr << "Невідомі параметри. Використання:\n"
                      << "  Lab2.exe <файл> all\n  Lab2.exe <файл> paths\n  Lab2.exe <файл> pair <u> <v>\n  Lab2.exe graph <файл>\n";
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "ПОМИЛКА: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
