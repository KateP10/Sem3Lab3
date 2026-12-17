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
static IGraph<int, int>* currentGraph = nullptr;
static std::string       currentGraphDescription = "(not created)";

static void resetCurrentGraph() {
    delete currentGraph;
    currentGraph = nullptr;
    currentGraphDescription = "(not created)";
}

// --- Input helpers ---
static int readIntegerInRange(const std::string& prompt,
    int minimumValue,
    int maximumValue) {
    while (true) {
        std::cout << prompt;
        int enteredValue;
        if (!(std::cin >> enteredValue)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "  Invalid input. Try again.\n";
            continue;
        }
        if (enteredValue < minimumValue || enteredValue > maximumValue) {
            std::cout << "  Out of range [" << minimumValue << ", "
                << maximumValue << "]. Try again.\n";
            continue;
        }
        return enteredValue;
    }
}

static double readDoubleInRange(const std::string& prompt,
    double minimumValue,
    double maximumValue) {
    while (true) {
        std::cout << prompt;
        double enteredValue;
        if (!(std::cin >> enteredValue)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "  Invalid input. Try again.\n";
            continue;
        }
        if (enteredValue < minimumValue || enteredValue > maximumValue) {
            std::cout << "  Out of range [" << minimumValue << ", "
                << maximumValue << "]. Try again.\n";
            continue;
        }
        return enteredValue;
    }
}

static bool readYesOrNo(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        std::string answer;
        std::cin >> answer;
        if (answer == "y" || answer == "Y") return true;
        if (answer == "n" || answer == "N") return false;
        std::cout << "  Enter y/n\n";
    }
}

// --- Graph description helpers ---
static std::string getGraphTypeName(int graphTypeChoice) {
    return graphTypeChoice == 1 ? "DenseGraph" : "SparseGraph";
}

static std::string getGraphDescription(int graphTypeChoice, bool isDirected) {
    return getGraphTypeName(graphTypeChoice) +
        (isDirected ? " (dir)" : " (undir)");
}

// --- Action handlers ---

static void handleCreateGeneratedGraph() {
    std::cout << "\n--- Create graph (generated) ---\n";
    std::cout << "Graph type:\n  1. DenseGraph\n  2. SparseGraph\n";
    int graphTypeChoice = readIntegerInRange("> ", 1, 2);

    std::cout << "Topology:\n"
        << "  1. Random\n"
        << "  2. Connected (for MST)\n"
        << "  3. DAG (for topo sort)\n";
    int topologyChoice = readIntegerInRange("> ", 1, 3);

    bool isDirected = false;
    if (topologyChoice == 3) {
        isDirected = true;
        std::cout << "  (DAG is directed - flag set)\n";
    }
    else if (topologyChoice == 1) {
        isDirected = readYesOrNo("Directed? (y/n): ");
    }
    else {
        std::cout << "  (connected - undirected, for Prim/Kruskal)\n";
    }

    int vertexCount = readIntegerInRange("Number of vertices: ", 1, 5000);
    unsigned randomSeed = static_cast<unsigned>(
        readIntegerInRange("Seed: ", 0, 2147483647));

    resetCurrentGraph();

    if (topologyChoice == 3) {
        if (graphTypeChoice == 1)
            currentGraph = generateDirectedAcyclicGraph<DenseGraph, int, int>(
                vertexCount, randomSeed);
        else
            currentGraph = generateDirectedAcyclicGraph<SparseGraph, int, int>(
                vertexCount, randomSeed);
        currentGraphDescription =
            getGraphTypeName(graphTypeChoice) + " (DAG)";
    }
    else if (topologyChoice == 2) {
        if (graphTypeChoice == 1)
            currentGraph = generateConnectedGraph<DenseGraph, int, int>(
                vertexCount, randomSeed);
        else
            currentGraph = generateConnectedGraph<SparseGraph, int, int>(
                vertexCount, randomSeed);
        currentGraphDescription =
            getGraphTypeName(graphTypeChoice) + " (connected)";
    }
    else {
        double edgeProbability =
            readDoubleInRange("Edge probability [0..1]: ", 0.0, 1.0);
        int maximumWeight =
            readIntegerInRange("Max weight: ", 1, 1000000);

        if (graphTypeChoice == 1)
            currentGraph = generateRandomGraph<DenseGraph, int, int>(
                vertexCount, edgeProbability, maximumWeight,
                isDirected, randomSeed);
        else
            currentGraph = generateRandomGraph<SparseGraph, int, int>(
                vertexCount, edgeProbability, maximumWeight,
                isDirected, randomSeed);

        currentGraphDescription =
            getGraphDescription(graphTypeChoice, isDirected);
    }

    std::cout << "Created: " << currentGraphDescription
        << ", V=" << currentGraph->vertexCount()
        << ", E=" << currentGraph->edgeCount() << "\n";
}

static void handleCreateManualGraph() {
    std::cout << "\n--- Create graph (manual input) ---\n";
    std::cout << "Graph type:\n  1. DenseGraph\n  2. SparseGraph\n";
    int graphTypeChoice = readIntegerInRange("> ", 1, 2);

    bool isDirected = readYesOrNo("Directed? (y/n): ");
    int vertexCount = readIntegerInRange("Number of vertices: ", 1, 100);

    resetCurrentGraph();

    if (graphTypeChoice == 1)
        currentGraph = new DenseGraph<int, int>(isDirected);
    else
        currentGraph = new SparseGraph<int, int>(isDirected);

    for (int vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex) {
        int vertexData = readIntegerInRange(
            "  data[" + std::to_string(vertexIndex) + "] = ",
            -1000000, 1000000);
        currentGraph->addVertex(vertexData);
    }

    currentGraphDescription =
        getGraphDescription(graphTypeChoice, isDirected);

    while (readYesOrNo("Add an edge? (y/n): ")) {
        int fromVertexId =
            readIntegerInRange("  from:   ", 0, vertexCount - 1);
        int toVertexId =
            readIntegerInRange("  to:     ", 0, vertexCount - 1);
        int edgeWeight =
            readIntegerInRange("  weight: ", -1000000, 1000000);
        currentGraph->addEdge(fromVertexId, toVertexId, edgeWeight);
    }

    std::cout << "Created: " << currentGraphDescription
        << ", V=" << currentGraph->vertexCount()
        << ", E=" << currentGraph->edgeCount() << "\n";
}

static void handleShowGraph() {
    if (!currentGraph) { std::cout << "Create a graph first.\n"; return; }
    printGraph(*currentGraph);
}

static void handleRunDijkstra() {
    if (!currentGraph) { std::cout << "Create a graph first.\n"; return; }

    int sourceVertexId = readIntegerInRange(
        "Source: ", 0,
        static_cast<int>(currentGraph->vertexCount()) - 1);

    try {
        double elapsedMilliseconds = timeItMs([&]() {
            dijkstraShortestPaths(*currentGraph,
                static_cast<std::size_t>(sourceVertexId));
            });

        auto shortestPathsResult = dijkstraShortestPaths(
            *currentGraph, static_cast<std::size_t>(sourceVertexId));

        printShortestPaths(shortestPathsResult,
            static_cast<std::size_t>(sourceVertexId),
            *currentGraph);

        std::cout << "Time: " << elapsedMilliseconds << " ms\n";
    }
    catch (const std::exception& error) {
        std::cout << "Error: " << error.what() << "\n";
    }
}

static void handleRunBellmanFord() {
    if (!currentGraph) { std::cout << "Create a graph first.\n"; return; }

    int sourceVertexId = readIntegerInRange(
        "Source: ", 0,
        static_cast<int>(currentGraph->vertexCount()) - 1);

    try {
        double elapsedMilliseconds = timeItMs([&]() {
            bellmanFordShortestPaths(*currentGraph,
                static_cast<std::size_t>(sourceVertexId));
            });

        auto shortestPathsResult = bellmanFordShortestPaths(
            *currentGraph, static_cast<std::size_t>(sourceVertexId));

        printShortestPaths(shortestPathsResult,
            static_cast<std::size_t>(sourceVertexId),
            *currentGraph);

        if (shortestPathsResult.hasNegativeCycle)
            std::cout << "!!! Negative cycle detected !!!\n";

        std::cout << "Time: " << elapsedMilliseconds << " ms\n";
    }
    catch (const std::exception& error) {
        std::cout << "Error: " << error.what() << "\n";
    }
}

static void handleRunPrim() {
    if (!currentGraph) { std::cout << "Create a graph first.\n"; return; }

    try {
        double elapsedMilliseconds = timeItMs([&]() {
            primMinimumSpanningTree(*currentGraph);
            });

        auto mstResult = primMinimumSpanningTree(*currentGraph);
        printMST(mstResult);

        std::cout << "Time: " << elapsedMilliseconds << " ms\n";
    }
    catch (const std::exception& error) {
        std::cout << "Error: " << error.what() << "\n";
    }
}

static void handleRunKruskal() {
    if (!currentGraph) { std::cout << "Create a graph first.\n"; return; }

    try {
        double elapsedMilliseconds = timeItMs([&]() {
            kruskalMinimumSpanningTree(*currentGraph);
            });

        auto mstResult = kruskalMinimumSpanningTree(*currentGraph);
        printMST(mstResult);

        std::cout << "Time: " << elapsedMilliseconds << " ms\n";
    }
    catch (const std::exception& error) {
        std::cout << "Error: " << error.what() << "\n";
    }
}

static void handleRunConnectedComponents() {
    if (!currentGraph) { std::cout << "Create a graph first.\n"; return; }

    try {
        double elapsedMilliseconds = timeItMs([&]() {
            findConnectedComponents(*currentGraph);
            });

        auto components = findConnectedComponents(*currentGraph);
        printComponents(components);

        std::cout << "Time: " << elapsedMilliseconds << " ms\n";
    }
    catch (const std::exception& error) {
        std::cout << "Error: " << error.what() << "\n";
    }
}

static void handleRunTopologicalSort() {
    if (!currentGraph) { std::cout << "Create a graph first.\n"; return; }

    try {
        double elapsedMilliseconds = timeItMs([&]() {
            topologicalSortDAG(*currentGraph);
            });

        auto topologicalOrder = topologicalSortDAG(*currentGraph);
        printTopoSort(topologicalOrder);

        std::cout << "Time: " << elapsedMilliseconds << " ms\n";
    }
    catch (const std::exception& error) {
        std::cout << "Error: " << error.what() << "\n";
    }
}

static void handleRunBenchmark() {
    int vertexCount = readIntegerInRange("Graph size N: ", 10, 10000);
    unsigned randomSeed = static_cast<unsigned>(
        readIntegerInRange("Seed: ", 0, 2147483647));

    std::cout << "Benchmark: Dijkstra on Dense vs Sparse\n"
        << "  N=" << vertexCount
        << ", seed=" << randomSeed << "\n";

    auto* denseGraph =
        generateConnectedGraph<DenseGraph, int, int>(vertexCount, randomSeed);
    auto* sparseGraph =
        generateConnectedGraph<SparseGraph, int, int>(vertexCount, randomSeed);

    double denseTimeMilliseconds = timeItMs([&]() {
        dijkstraShortestPaths(*denseGraph, 0);
        });
    double sparseTimeMilliseconds = timeItMs([&]() {
        dijkstraShortestPaths(*sparseGraph, 0);
        });

    std::cout << "  DenseGraph:  " << denseTimeMilliseconds << " ms\n"
        << "  SparseGraph: " << sparseTimeMilliseconds << " ms\n";

    try {
        CsvWriter csvWriter("benchmark.csv");
        csvWriter.header("graph,time_ms");
        csvWriter.row("dense," + std::to_string(denseTimeMilliseconds));
        csvWriter.row("sparse," + std::to_string(sparseTimeMilliseconds));
        std::cout << "  -> benchmark.csv\n";
    }
    catch (const std::exception& error) {
        std::cout << "  (CSV: " << error.what() << ")\n";
    }

    delete denseGraph;
    delete sparseGraph;
}

static void handleExportToCsv() {
    if (!currentGraph) { std::cout << "Create a graph first.\n"; return; }

    std::string filename;
    std::cout << "Filename: ";
    std::cin >> filename;

    try {
        CsvWriter csvWriter(filename);
        csvWriter.header("from,to,weight");

        currentGraph->forEachEdge(
            [&](std::size_t fromVertexId,
                std::size_t toVertexId,
                const int& edgeWeight) {
                    csvWriter.row(
                        std::to_string(fromVertexId) + "," +
                        std::to_string(toVertexId) + "," +
                        std::to_string(edgeWeight));
            });

        std::cout << "Saved: " << filename << "\n";
    }
    catch (const std::exception& error) {
        std::cout << "Error: " << error.what() << "\n";
    }
}

static void handleRunUnitTests() {
    std::cout << "\n--- Running unit tests ---\n";
    int failedTestCount = runAllTests();

    if (failedTestCount == 0) {
        std::cout << "All tests passed.\n";
    }
    else {
        std::cout << "Failed tests: " << failedTestCount << "\n";
    }
}

// --- Menu ---

static void printMainMenu() {
    std::cout << "\n"
        << "+--------------------------------------------------+\n"
        << "  Graph: " << currentGraphDescription << "\n"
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
        printMainMenu();
        int menuChoice = readIntegerInRange("> ", 0, 12);

        switch (menuChoice) {
        case 0:  resetCurrentGraph();           return 0;
        case 1:  handleCreateGeneratedGraph();  break;
        case 2:  handleCreateManualGraph();     break;
        case 3:  handleShowGraph();             break;
        case 4:  handleRunDijkstra();           break;
        case 5:  handleRunBellmanFord();        break;
        case 6:  handleRunPrim();               break;
        case 7:  handleRunKruskal();            break;
        case 8:  handleRunConnectedComponents(); break;
        case 9:  handleRunTopologicalSort();    break;
        case 10: handleRunBenchmark();          break;
        case 11: handleExportToCsv();           break;
        case 12: handleRunUnitTests();          break;
        }
    }
}