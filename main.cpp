#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <queue>
#include <climits>
#include <algorithm>
#include <iomanip>
#include <chrono>
#include <string>
using namespace std;

// ─── Структура дуги в списке смежности ───────────────────────────────────────
struct Edge {
    int to, rev;   // куда ведёт; индекс обратной дуги в списке to
    long long cap; // остаточная пропускная способность
    long long flow;// реальный поток (только для прямых дуг)
    bool forward;  // прямая ли дуга (для вывода)
};

// ─── Граф ────────────────────────────────────────────────────────────────────
struct Graph {
    int n;
    vector<vector<Edge>> g;

    Graph(int n) : n(n), g(n) {}

    // Добавляем прямую дугу u→v ёмкостью cap
    // Возвращаем индекс прямой дуги в g[u]
    int addEdge(int u, int v, long long cap) {
        int iu = (int)g[u].size();
        int iv = (int)g[v].size();
        g[u].push_back({v, iv, cap, 0LL, true});
        g[v].push_back({u, iu, 0LL, 0LL, false}); // обратная дуга, ёмкость 0
        return iu;
    }
};

// ─── BFS: ищем дополняющий путь s→t, заполняем parent ───────────────────────
// parent[v] = {u, индекс дуги u→v в g[u]}
bool bfs(Graph& gr, int s, int t, vector<pair<int,int>>& parent) {
    int n = gr.n;
    parent.assign(n, {-1, -1});
    vector<bool> visited(n, false);
    queue<int> q;
    q.push(s);
    visited[s] = true;
    while (!q.empty()) {
        int u = q.front(); q.pop();
        for (int i = 0; i < (int)gr.g[u].size(); i++) {
            auto& e = gr.g[u][i];
            if (!visited[e.to] && e.cap > 0) {
                visited[e.to] = true;
                parent[e.to] = {u, i};
                if (e.to == t) return true;
                q.push(e.to);
            }
        }
    }
    return false;
}

// ─── Edmonds-Karp ─────────────────────────────────────────────────────────────
long long edmondsKarp(Graph& gr, int s, int t) {
    long long maxFlow = 0;
    vector<pair<int,int>> parent;

    while (bfs(gr, s, t, parent)) {
        // Найти узкое место
        long long pushed = LLONG_MAX;
        for (int v = t; v != s; ) {
            auto [u, i] = parent[v];
            pushed = min(pushed, gr.g[u][i].cap);
            v = u;
        }
        // Обновить остаточные ёмкости и поток
        for (int v = t; v != s; ) {
            auto [u, i] = parent[v];
            gr.g[u][i].cap  -= pushed;
            gr.g[u][i].flow += pushed;
            int j = gr.g[u][i].rev;
            gr.g[v][j].cap  += pushed;
            gr.g[v][j].flow -= pushed;
            v = u;
        }
        maxFlow += pushed;
    }
    return maxFlow;
}

// ─── Чтение DIMACS max-flow ───────────────────────────────────────────────────
// Формат: https://lpsolve.sourceforge.net/5.5/DIMACS_maxf.htm
//
// c  комментарий
// p max NODES ARCS
// n ID s          <- источник
// n ID t          <- сток
// a SRC DST CAP
//
// Отрицательные дуги (cap < 0): реверсируем направление, ёмкость = |cap|

bool readDIMACS(const string& filename, Graph*& gr, int& s, int& t) {
    ifstream fin(filename);
    if (!fin.is_open()) {
        cerr << "Не удалось открыть файл: " << filename << "\n";
        return false;
    }

    int nodes = 0, arcs = 0;
    s = -1; t = -1;
    gr = nullptr;

    // Временный буфер дуг (читаем до создания графа)
    struct ArcBuf { int u, v; long long cap; };
    vector<ArcBuf> arcBuf;

    string line;
    while (getline(fin, line)) {
        if (line.empty()) continue;
        istringstream ss(line);
        char type;
        ss >> type;

        if (type == 'c') {
            // комментарий — пропускаем
        } else if (type == 'p') {
            string prob;
            ss >> prob >> nodes >> arcs;
            gr = new Graph(nodes + 1); // узлы нумеруются с 1
        } else if (type == 'n') {
            int id; char role;
            ss >> id >> role;
            if (role == 's') s = id;
            else if (role == 't') t = id;
        } else if (type == 'a') {
            int u, v; long long cap;
            ss >> u >> v >> cap;
            if (cap < 0) {
                // реверсируем дугу
                swap(u, v);
                cap = -cap;
            }
            arcBuf.push_back({u, v, cap});
        }
    }

    if (!gr || s == -1 || t == -1) {
        cerr << "Некорректный DIMACS файл: " << filename << "\n";
        delete gr; gr = nullptr;
        return false;
    }

    for (auto& a : arcBuf)
        gr->addEdge(a.u, a.v, a.cap);

    return true;
}

// ─── Вывод потоков по дугам ───────────────────────────────────────────────────
void printFlows(const Graph& gr) {
    cout << "\nПотоки по дугам (ненулевые):\n";
    cout << left << setw(8) << "Из" << setw(8) << "В" << "Поток\n";
    cout << string(24, '-') << "\n";
    for (int u = 1; u < gr.n; u++) {
        for (auto& e : gr.g[u]) {
            if (e.forward && e.flow > 0) {
                cout << left << setw(8) << u << setw(8) << e.to << e.flow << "\n";
            }
        }
    }
}

// ─── main ─────────────────────────────────────────────────────────────────────
int main(int argc, char* argv[]) {
    // Если имя файла передано аргументом — читаем его,
    // иначе запрашиваем у пользователя
    string filename;
    if (argc >= 2) {
        filename = argv[1];
    } else {
        cout << "Введите путь к DIMACS-файлу (или Enter для встроенного примера): ";
        getline(cin, filename);
    }

    Graph* gr = nullptr;
    int s, t;

    if (filename.empty()) {
        // ── Встроенный пример из учебника Тахи ──────────────────────────────
        // Граф: 6 узлов, источник=1, сток=6
        //  1→2 (2), 1→3 (3)
        //  2→4 (3), 2→5 (1)
        //  3→2 (1), 3→5 (2)
        //  4→6 (2), 5→6 (3)
        // Максимальный поток = 5
        cout << "\nИспользуется встроенный пример (ответ = 5)\n";
        gr = new Graph(7); // узлы 1..6
        s = 1; t = 6;
        gr->addEdge(1, 2, 2);
        gr->addEdge(1, 3, 3);
        gr->addEdge(2, 4, 3);
        gr->addEdge(2, 5, 1);
        gr->addEdge(3, 2, 1);
        gr->addEdge(3, 5, 2);
        gr->addEdge(4, 6, 2);
        gr->addEdge(5, 6, 3);
    } else {
        if (!readDIMACS(filename, gr, s, t)) return 1;
    }

    cout << "\nИсточник: " << s << "  Сток: " << t << "\n";

    auto t0 = chrono::steady_clock::now();
    long long flow = edmondsKarp(*gr, s, t);
    auto t1 = chrono::steady_clock::now();

    double ms = chrono::duration<double, milli>(t1 - t0).count();

    printFlows(*gr);

    cout << "Максимальный поток: " << flow << "\n";
    cout << "Время решения: " << fixed << setprecision(2) << ms << " мс\n";

    delete gr;
    return 0;
}