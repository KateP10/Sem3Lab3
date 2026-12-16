#include "Graph.h"
#include "Algorithms.h"
#include "Generator.h"
#include "Benchmark.h"
#include "ConsoleView.h"
#include "tests.h"

#include <iostream>
#include <limits>
#include <string>

using namespace lab3;
using lab2::ArraySequence;

// --- Session state ---
static IGraph<int, int>* g_graph = nullptr;
static std::string        g_desc = "(not created)";

static void resetGraph() {
    delete g_graph;
    g_graph = nullptr;
    g_desc = "(not created)";
}

// --- Input helpers ---
static int readInt(const std::string& prompt, int lo, int hi) {
    while (true) {
        std::cout << prompt;
        int x;
        if (!(std::cin >> x)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "  Invalid input. Try again.\n";
            continue;
        }
        if (x < lo || x > hi) {
            std::cout << "  Out of range [" << lo << ", " << hi << "]. Try again.\n";
            continue;
        }
        return x;
    }
}

static double readDouble(const std::string& prompt, double lo, double hi) {
    while (true) {
        std::cout << prompt;
        double x;
        if (!(std::cin >> x)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "  Invalid input. Try again.\n";
            continue;
        }
        if (x < lo || x > hi) {
            std::cout << "  Out of range [" << lo << ", " << hi << "]. Try again.\n";
            continue;
        }
        return x;
    }
}

static bool readYesNo(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        std::string s;
        std::cin >> s;
        if (s == "y" || s == "Y") return true;
        if (s == "n" || s == "N") return false;
        std::cout << "  Enter y/n\n";
    }
}

// --- Graph description helpers (avoid const char* + const char*) ---
static std::string graphName(int gtype) {
    return gtype == 1 ? "DenseGraph" : "SparseGraph";
}
static std::string graphDesc(int gtype, bool directed) {
    return graphName(gtype) + (directed ? " (dir)" : " (undir)");
}

// --- Action handlers ---

static void createGenerated() {
    std::cout << "\n--- Create graph (generated) ---\n";
    std::cout << "Graph type:\n  1. DenseGraph\n  2. SparseGraph\n";
    int gtype = readInt("> ", 1, 2);

    std::cout << "Topology:\n  1. Random\n  2. Connected (for MST)\n  3. DAG (for topo sort)\n";
    int topo = readInt("> ", 1, 3);

    bool directed = false;
    if (topo == 3) {
        directed = true;
        std::cout << "  (DAG is directed - flag set)\n";
    }
    else if (topo == 1) {
        directed = readYesNo("Directed? (y/n): ");
    }
    else {
        std::cout << "  (connected - undirected, for Prim/Kruskal)\n";
    }

    int n = readInt("Number of vertices: ", 1, 5000);
    unsigned seed = static_cast<unsigned>(readInt("Seed: ", 0, 2147483647));

    resetGraph();

    if (topo == 3) {
        if (gtype == 1) g_graph = generateDAG<DenseGraph, int, int>(n, seed);
        else            g_graph = generateDAG<SparseGraph, int, int>(n, seed);
        g_desc = graphName(gtype) + " (DAG)";
    }
    else if (topo == 2) {
        if (gtype == 1) g_graph = generateConnected<DenseGraph, int, int>(n, seed);
        else            g_graph = generateConnected<SparseGraph, int, int>(n, seed);
        g_desc = graphName(gtype) + " (connected)";
    }
    else {
        double p = readDouble("Edge probability [0..1]: ", 0.0, 1.0);
        int maxW = readInt("Max weight: ", 1, 1000000);
        if (gtype == 1)
            g_graph = generateRandom<DenseGraph, int, int>(n, p, maxW, directed, seed);
        else
            g_graph = generateRandom<SparseGraph, int, int>(n, p, maxW, directed, seed);
        g_desc = graphDesc(gtype, directed);
    }

    std::cout << "Created: " << g_desc
        << ", V=" << g_graph->vertexCount()
        << ", E=" << g_graph->edgeCount() << "\n";
}

static void createManual() {
    std::cout << "\n--- Create graph (manual input) ---\n";
    std::cout << "Graph type:\n  1. DenseGraph\n  2. SparseGraph\n";
    int gtype = readInt("> ", 1, 2);

    bool directed = readYesNo("Directed? (y/n): ");
    int n = readInt("Number of vertices: ", 1, 100);

    resetGraph();
    if (gtype == 1) g_graph = new DenseGraph<int, int>(directed);
    else            g_graph = new SparseGraph<int, int>(directed);

    for (int i = 0; i < n; ++i) {
        int data = readInt("  data[" + std::to_string(i) + "] = ", -1000000, 1000000);
        g_graph->addVertex(data);
    }
    g_desc = graphDesc(gtype, directed);

    while (readYesNo("Add an edge? (y/n): ")) {
        int u = readInt("  from:   ", 0, n - 1);
        int v = readInt("  to:     ", 0, n - 1);
        int w = readInt("  weight: ", -1000000, 1000000);
        g_graph->addEdge(u, v, w);
    }

    std::cout << "Created: " << g_desc
        << ", V=" << g_graph->vertexCount()
        << ", E=" << g_graph->edgeCount() << "\n";
}

static void showGraph() {
    if (!g_graph) { std::cout << "Create a graph first.\n"; return; }
    printGraph(*g_graph);
}

static void runDijkstra() {
    if (!g_graph) { std::cout << "Create a graph first.\n"; return; }
    int src = readInt("Source: ", 0, static_cast<int>(g_graph->vertexCount()) - 1);
    try {
        double t = timeItMs([&]() { dijkstra(*g_graph, src); });
        auto res = dijkstra(*g_graph, src);
        printShortestPaths(res, static_cast<std::size_t>(src), *g_graph);
        std::cout << "Time: " << t << " ms\n";
    }
    catch (const std::exception& e) {
        std::cout << "Error: " << e.what() << "\n";
    }
}

static void runBellmanFord() {
    if (!g_graph) { std::cout << "Create a graph first.\n"; return; }
    int src = readInt("Source: ", 0, static_cast<int>(g_graph->vertexCount()) - 1);
    try {
        double t = timeItMs([&]() { bellmanFord(*g_graph, src); });
        auto res = bellmanFord(*g_graph, src);
        printShortestPaths(res, static_cast<std::size_t>(src), *g_graph);
        if (res.hasNegativeCycle)
            std::cout << "!!! Negative cycle detected !!!\n";
        std::cout << "Time: " << t << " ms\n";
    }
    catch (const std::exception& e) {
        std::cout << "Error: " << e.what() << "\n";
    }
}

static void runPrim() {
    if (!g_graph) { std::cout << "Create a graph first.\n"; return; }
    try {
        double t = timeItMs([&]() { prim(*g_graph); });
        auto res = prim(*g_graph);
        printMST(res);
        std::cout << "Time: " << t << " ms\n";
    }
    catch (const std::exception& e) {
        std::cout << "Error: " << e.what() << "\n";
    }
}

static void runKruskal() {
    if (!g_graph) { std::cout << "Create a graph first.\n"; return; }
    try {
        double t = timeItMs([&]() { kruskal(*g_graph); });
        auto res = kruskal(*g_graph);
        printMST(res);
        std::cout << "Time: " << t << " ms\n";
    }
    catch (const std::exception& e) {
        std::cout << "Error: " << e.what() << "\n";
    }
}

static void runComponents() {
    if (!g_graph) { std::cout << "Create a graph first.\n"; return; }
    try {
        double t = timeItMs([&]() { connectedComponents(*g_graph); });
        auto comps = connectedComponents(*g_graph);
        printComponents(comps);
        std::cout << "Time: " << t << " ms\n";
    }
    catch (const std::exception& e) {
        std::cout << "Error: " << e.what() << "\n";
    }
}

static void runTopoSort() {
    if (!g_graph) { std::cout << "Create a graph first.\n"; return; }
    try {
        double t = timeItMs([&]() { topologicalSort(*g_graph); });
        auto order = topologicalSort(*g_graph);
        printTopoSort(order);
        std::cout << "Time: " << t << " ms\n";
    }
    catch (const std::exception& e) {
        std::cout << "Error: " << e.what() << "\n";
    }
}

static void runBenchmark() {
    int n = readInt("Graph size N: ", 10, 10000);
    unsigned seed = static_cast<unsigned>(readInt("Seed: ", 0, 2147483647));

    std::cout << "Benchmark: Dijkstra on Dense vs Sparse\n"
        << "  N=" << n << ", seed=" << seed << "\n";

    auto* dense = generateConnected<DenseGraph, int, int>(n, seed);
    auto* sparse = generateConnected<SparseGraph, int, int>(n, seed);

    double td = timeItMs([&]() { dijkstra(*dense, 0); });
    double ts = timeItMs([&]() { dijkstra(*sparse, 0); });

    std::cout << "  DenseGraph:  " << td << " ms\n"
        << "  SparseGraph: " << ts << " ms\n";

    try {
        CsvWriter csv("benchmark.csv");
        csv.header("graph,time_ms");
        csv.row("dense," + std::to_string(td));
        csv.row("sparse," + std::to_string(ts));
        std::cout << "  -> benchmark.csv\n";
    }
    catch (const std::exception& e) {
        std::cout << "  (CSV: " << e.what() << ")\n";
    }

    delete dense;
    delete sparse;
}

static void exportCsv() {
    if (!g_graph) { std::cout << "Create a graph first.\n"; return; }
    std::string fn;
    std::cout << "Filename: ";
    std::cin >> fn;
    try {
        CsvWriter csv(fn);
        csv.header("from,to,weight");
        g_graph->forEachEdge([&](std::size_t u, std::size_t v, const int& w) {
            csv.row(std::to_string(u) + "," + std::to_string(v) + "," + std::to_string(w));
            });
        std::cout << "Saved: " << fn << "\n";
    }
    catch (const std::exception& e) {
        std::cout << "Error: " << e.what() << "\n";
    }
}

static void runTestsMenu() {
    std::cout << "\n--- Running unit tests ---\n";
    int failed = runAllTests();
    if (failed == 0) {
        std::cout << "All tests passed.\n";
    }
    else {
        std::cout << "Failed tests: " << failed << "\n";
    }
}

// --- Menu ---

static void printMenu() {
    std::cout << "\n"
        << "+--------------------------------------------------+\n"
        << "  Graph: " << g_desc << "\n"
        << "+--------------------------------------------------+\n"
        << "  1. Create graph (generated)\n"
        << "  2. Create graph (manual)\n"
        << "  3. Show graph\n"
        << "  4. Dijkstra\n"
        << "  5. Bellman-Ford\n"
        << "  6. Prim (MST)\n"
        << "  7. Kruskal (MST)\n"
        << "  8. Connected components\n"
        << "  9. Topological sort\n"
        << " 10. Benchmark: Dense vs Sparse\n"
        << " 11. Export to CSV\n"
        << " 12. Run unit tests\n"
        << "  0. Exit\n"
        << "+--------------------------------------------------+\n";
}

int main() {
    std::cout << "=== Lab 3: Graph algorithms ===\n";

    while (true) {
        printMenu();
        int choice = readInt("> ", 0, 12);

        switch (choice) {
        case 0:  resetGraph(); return 0;
        case 1:  createGenerated();  break;
        case 2:  createManual();     break;
        case 3:  showGraph();        break;
        case 4:  runDijkstra();      break;
        case 5:  runBellmanFord();   break;
        case 6:  runPrim();          break;
        case 7:  runKruskal();       break;
        case 8:  runComponents();    break;
        case 9:  runTopoSort();      break;
        case 10: runBenchmark();     break;
        case 11: exportCsv();        break;
        case 12: runTestsMenu();     break;
        }
    }
}