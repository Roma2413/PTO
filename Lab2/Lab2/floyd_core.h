// floyd_core.h — спільне ядро: читання матриці відстаней, перевірка введення,
// алгоритм Флойда–Уоршелла, відновлення шляху, вивід матриць.
// Автор: Джамбов Роман, група БІКСд-25, варіант 3
#pragma once
#include <vector>
#include <string>
#include <sstream>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <limits>
#include <stdexcept>
#include <cctype>

namespace fw {

// "Нескінченність" — ребра немає. Беремо великий, але безпечний для додавання запас.
const long long INF = std::numeric_limits<long long>::max() / 4;
// Позначка "мінус нескінченність" — шлях проходить через від'ємний цикл.
const long long NEG_INF = std::numeric_limits<long long>::min() / 4;
const int MAX_N = 2000;

using Matrix = std::vector<std::vector<long long>>;
using IntMatrix = std::vector<std::vector<int>>;

// Перетворює одне "слово" з матриці у число. Допустимо: ціле число, ∞, inf, INF, -, x.
// Кидає std::runtime_error з поясненням, якщо слово некоректне.
inline long long parseToken(const std::string& t, int row, int col) {
    if (t == "\xE2\x88\x9E" /* ∞ у UTF-8 */ || t == "inf" || t == "INF" || t == "Inf" ||
        t == "-" || t == "x" || t == "X")
        return INF;
    size_t pos = 0;
    if (t[0] == '+' || t[0] == '-') pos = 1;
    if (pos >= t.size()) throw std::runtime_error("");
    for (size_t i = pos; i < t.size(); ++i)
        if (!std::isdigit(static_cast<unsigned char>(t[i]))) {
            std::ostringstream m;
            m << "Некоректне значення \"" << t << "\" у рядку " << row + 1 << ", стовпці " << col + 1
              << ". Допустимі: цілі числа, INF або \xE2\x88\x9E.";
            throw std::runtime_error(m.str());
        }
    if (t.size() - pos > 9) {
        std::ostringstream m;
        m << "Занадто велике число \"" << t << "\" у рядку " << row + 1 << ", стовпці " << col + 1 << ".";
        throw std::runtime_error(m.str());
    }
    return std::stoll(t);
}

// Розбирає текст (рядки матриці) у квадратну матрицю. Перевіряє:
// - кожне значення коректне; - матриця квадратна; - діагональ = 0.
inline Matrix parseMatrix(const std::vector<std::string>& lines) {
    Matrix m;
    for (const auto& rawLine : lines) {
        std::istringstream ss(rawLine);
        std::string tok;
        std::vector<long long> row;
        while (ss >> tok) row.push_back(parseToken(tok, (int)m.size(), (int)row.size()));
        if (!row.empty()) m.push_back(row);
    }
    if (m.empty()) throw std::runtime_error("Матриця порожня.");
    size_t n = m.size();
    if (n > (size_t)MAX_N) throw std::runtime_error("Занадто багато вершин (максимум 2000).");
    for (size_t i = 0; i < n; ++i)
        if (m[i].size() != n) {
            std::ostringstream e;
            e << "Матриця не квадратна: у рядку " << i + 1 << " " << m[i].size()
              << " значень, а рядків " << n << ".";
            throw std::runtime_error(e.str());
        }
    for (size_t i = 0; i < n; ++i)
        if (m[i][i] != 0) {
            std::ostringstream e;
            e << "Елемент на діагоналі [" << i + 1 << "][" << i + 1 << "] має дорівнювати 0.";
            throw std::runtime_error(e.str());
        }
    return m;
}

inline Matrix readMatrixFromFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Не вдалося відкрити файл: " + path);
    std::vector<std::string> lines;
    std::string line;
    bool first = true;
    while (std::getline(in, line)) {
        if (first && line.size() >= 3 && (unsigned char)line[0] == 0xEF && (unsigned char)line[1] == 0xBB &&
            (unsigned char)line[2] == 0xBF)
            line = line.substr(3);  // прибрати BOM
        first = false;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(line);
    }
    return parseMatrix(lines);
}

// Результат роботи алгоритму.
struct Result {
    Matrix dist;      // матриця мінімальних відстаней
    IntMatrix next;   // матриця найкоротших шляхів: next[i][j] — наступна вершина після i на шляху i->j
    bool hasNegativeCycle = false;
};

// Ініціалізація матриць перед алгоритмом.
inline Result init(const Matrix& w) {
    int n = (int)w.size();
    Result r;
    r.dist = w;
    r.next.assign(n, std::vector<int>(n, -1));
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            if (i != j && w[i][j] < INF) r.next[i][j] = j;
            else if (i == j) r.next[i][j] = i;
    return r;
}

// Після основного циклу: якщо dist[k][k] < 0 — вершина k лежить на від'ємному циклі.
// Тоді для всіх i, j, де i -> k і k -> j досяжні, найкоротшого шляху не існує (-∞).
inline void markNegativeCycles(Result& r) {
    int n = (int)r.dist.size();
    std::vector<int> neg;
    for (int k = 0; k < n; ++k)
        if (r.dist[k][k] < 0) neg.push_back(k);
    r.hasNegativeCycle = !neg.empty();
    if (neg.empty()) return;
    Matrix d = r.dist;
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            for (int k : neg)
                if (d[i][k] < INF && d[k][j] < INF) {
                    r.dist[i][j] = NEG_INF;
                    r.next[i][j] = -1;
                    break;
                }
}

// Послідовний алгоритм Флойда–Уоршелла. O(n^3).
inline Result floydSequential(const Matrix& w) {
    Result r = init(w);
    int n = (int)w.size();
    for (int k = 0; k < n; ++k)                 // проміжна вершина
        for (int i = 0; i < n; ++i) {           // звідки
            if (r.dist[i][k] >= INF) continue;  // через k з i не пройти
            for (int j = 0; j < n; ++j) {       // куди
                if (r.dist[k][j] >= INF) continue;
                long long via = r.dist[i][k] + r.dist[k][j];
                if (via < r.dist[i][j]) {
                    r.dist[i][j] = via;
                    r.next[i][j] = r.next[i][k];
                }
            }
        }
    markNegativeCycles(r);
    return r;
}

// Відновлення шляху u -> v (індекси з 0). Повертає порожній вектор, якщо шляху немає.
inline std::vector<int> buildPath(const Result& r, int u, int v) {
    std::vector<int> path;
    if (r.dist[u][v] >= INF || r.dist[u][v] <= NEG_INF || r.next[u][v] == -1) return path;
    path.push_back(u);
    int cur = u, guard = 0, n = (int)r.dist.size();
    while (cur != v && guard++ <= n) {
        cur = r.next[cur][v];
        if (cur == -1) return {};
        path.push_back(cur);
    }
    return path;
}

inline std::string cell(long long v) {
    if (v >= INF) return "\xE2\x88\x9E";
    if (v <= NEG_INF) return "-\xE2\x88\x9E";
    return std::to_string(v);
}

// Вивід матриці з нумерацією вершин з 1. Ширина колонок — по найдовшому значенню.
inline void printMatrix(const Matrix& m, const std::string& title, std::ostream& out = std::cout) {
    int n = (int)m.size();
    out << title << "\n";
    out << "      ";
    for (int j = 0; j < n; ++j) out << std::setw(5) << j + 1;
    out << "\n";
    for (int i = 0; i < n; ++i) {
        out << std::setw(4) << i + 1 << " |";
        for (int j = 0; j < n; ++j) {
            std::string c = cell(m[i][j]);
            // символ ∞ займає 3 байти, але 1 позицію на екрані — вирівнюємо вручну
            int visible = (c.find("\xE2\x88\x9E") != std::string::npos) ? (int)c.size() - 2 : (int)c.size();
            out << std::string(5 - visible > 0 ? 5 - visible : 1, ' ') << c;
        }
        out << "\n";
    }
}

// Матриця найкоротших шляхів: next[i][j] (номер наступної вершини, з 1), "-" — шляху немає.
inline void printNextMatrix(const IntMatrix& nx, const std::string& title, std::ostream& out = std::cout) {
    int n = (int)nx.size();
    out << title << "\n";
    out << "      ";
    for (int j = 0; j < n; ++j) out << std::setw(5) << j + 1;
    out << "\n";
    for (int i = 0; i < n; ++i) {
        out << std::setw(4) << i + 1 << " |";
        for (int j = 0; j < n; ++j) {
            if (nx[i][j] == -1) out << std::setw(5) << "-";
            else out << std::setw(5) << nx[i][j] + 1;
        }
        out << "\n";
    }
}

inline std::string pathToString(const std::vector<int>& p) {
    std::string s;
    for (size_t i = 0; i < p.size(); ++i) {
        if (i) s += " -> ";
        s += std::to_string(p[i] + 1);
    }
    return s;
}

// Пояснення для пари вершин (u, v — з 0).
inline void printPair(const Result& r, int u, int v, std::ostream& out = std::cout) {
    out << "Шлях " << u + 1 << " -> " << v + 1 << ": ";
    long long d = r.dist[u][v];
    if (d >= INF) { out << "не існує (вершина " << v + 1 << " недосяжна з " << u + 1 << ")\n"; return; }
    if (d <= NEG_INF) {
        out << "найкоротшого шляху не існує — маршрут проходить через від'ємний цикл (довжина -\xE2\x88\x9E)\n";
        return;
    }
    out << pathToString(buildPath(r, u, v)) << ",  довжина = " << d << "\n";
}

}  // namespace fw
