#include "tests.h"

#include "Graph.h"
#include "Algorithms.h"
#include "PriorityQueue.h"
#include "Generator.h"

#include <iostream>
#include <stdexcept>

namespace lab3 {

    static int g_failures = 0;

#define CHECK(cond) do { \
    if (!(cond)) { \
        std::cerr << "FAIL: " << #cond << " at line " << __LINE__ << "\n"; \
        ++g_failures; \
    } \
} while (0)

    static void testArraySequence() {
        lab2::ArraySequence<int> s;
        s.Append(1); s.Append(2); s.Append(3);
        CHECK(s.Length() == 3);
        CHECK(s.Get(0) == 1);
        CHECK(s.Get(2) == 3);
        s.Set(1, 42);
        CHECK(s.Get(1) == 42);
        int last = s.RemoveLast();
        CHECK(last == 3);
        CHECK(s.Length() == 2);
    }

    static void testAvl() {
        lab2::AvlTree<int, int> t;
        t.insert(5, 50);
        t.insert(3, 30);
        t.insert(7, 70);
        t.insert(1, 10);
        t.insert(2, 20);
        CHECK(t.contains(5));
        CHECK(t.contains(3));
        CHECK(!t.contains(100));
        CHECK(*t.find(7) == 70);
        t.erase(5);
        CHECK(!t.contains(5));
        CHECK(t.size() == 4);
    }

    static void testAvlForEach() {
        lab2::AvlTree<int, int> t;
        for (int i = 0; i < 10; ++i) t.insert(i, i * 10);
        int sum = 0;
        t.forEach([&sum](int, int v) { sum += v; });
        CHECK(sum == 450);

        int sum2 = 0;
        t.rangeForEach(3, 6, [&sum2](int k, int v) { sum2 += k * 100 + v; });
        CHECK(sum2 == 1980);
    }

    static void testPriorityQueue() {
        lab2::PriorityQueue<int, double> pq;
        pq.Enqueue(1, 5.0);
        pq.Enqueue(2, 1.0);
        pq.Enqueue(3, 3.0);
        CHECK(pq.Dequeue() == 2);
        CHECK(pq.Dequeue() == 3);
        CHECK(pq.Dequeue() == 1);
        CHECK(pq.Empty());

        bool thrown = false;
        try { pq.InsertAt(0, 99); }
        catch (const std::logic_error&) { thrown = true; }
        CHECK(thrown);

        thrown = false;
        try { pq.Remove(1); }
        catch (const std::logic_error&) { thrown = true; }
        CHECK(thrown);
    }

    static void testDenseGraph() {
        DenseGraph<int, double> g(false);
        g.addVertex(0); g.addVertex(1); g.addVertex(2);
        g.addEdge(0, 1, 1.5);
        CHECK(g.hasEdge(0, 1));
        CHECK(g.hasEdge(1, 0));
        CHECK(!g.hasEdge(0, 2));
        CHECK(g.getEdgeWeight(0, 1) == 1.5);
        CHECK(g.vertexCount() == 3);
        CHECK(g.edgeCount() == 1);
    }

    static void testSparseGraph() {
        SparseGraph<int, double> g(false);
        g.addVertex(0); g.addVertex(1); g.addVertex(2);
        g.addEdge(0, 1, 1.5);
        CHECK(g.hasEdge(0, 1));
        CHECK(g.hasEdge(1, 0));
        CHECK(!g.hasEdge(0, 2));
        CHECK(g.getEdgeWeight(0, 1) == 1.5);
        CHECK(g.vertexCount() == 3);
        CHECK(g.edgeCount() == 1);
    }

    static void testDenseSparseEquivalence() {
        DenseGraph<int, int> dg(true);
        SparseGraph<int, int> sg(true);
        for (int i = 0; i < 5; ++i) { dg.addVertex(i); sg.addVertex(i); }
        dg.addEdge(0, 1, 10); sg.addEdge(0, 1, 10);
        dg.addEdge(1, 2, 20); sg.addEdge(1, 2, 20);
        dg.addEdge(2, 3, 30); sg.addEdge(2, 3, 30);

        CHECK(dg.hasEdge(0, 1) == sg.hasEdge(0, 1));
        CHECK(dg.hasEdge(2, 3) == sg.hasEdge(2, 3));
        CHECK(dg.hasEdge(3, 0) == sg.hasEdge(3, 0));
        CHECK(dg.getEdgeWeight(0, 1) == sg.getEdgeWeight(0, 1));

        int dsum = 0, ssum = 0;
        dg.forEachNeighbor(1, [&](std::size_t, const int& w) { dsum += w; });
        sg.forEachNeighbor(1, [&](std::size_t, const int& w) { ssum += w; });
        CHECK(dsum == ssum);
    }

    static void testDijkstra() {
        DenseGraph<int, int> g(false);
        for (int i = 0; i < 5; ++i) g.addVertex(i);
        g.addEdge(0, 1, 10);
        g.addEdge(0, 2, 3);
        g.addEdge(2, 1, 1);
        g.addEdge(1, 3, 2);
        g.addEdge(2, 3, 8);
        g.addEdge(3, 4, 7);
        g.addEdge(2, 4, 2);

        auto r = dijkstraShortestPaths(g, 0);
        CHECK(r.distances.Get(0) == 0);
        CHECK(r.distances.Get(1) == 4);
        CHECK(r.distances.Get(2) == 3);
        CHECK(r.distances.Get(3) == 6);
        CHECK(r.distances.Get(4) == 5);

        // У вершины 0 нет предыдущей (источник)
        CHECK(!r.previousVertices.Get(0).hasValue);

        // У вершины 4 предыдущая — 2
        CHECK(r.previousVertices.Get(4).hasValue);
        CHECK(r.previousVertices.Get(4).storedValue == 2);
    }

    static void testBellmanFordNegativeCycle() {
        DenseGraph<int, int> g(true); 
        for (int i = 0; i < 3; ++i) g.addVertex(i);
        g.addEdge(0, 1, 1);
        g.addEdge(1, 2, 1);
        g.addEdge(2, 0, -10);

        auto r = bellmanFordShortestPaths(g, 0);
        CHECK(r.hasNegativeCycle);
    }

    static void testPrimKruskal() {
        auto* g = generateConnectedGraph<DenseGraph, int, int>(20, 42);
        auto p = primMinimumSpanningTree(*g);
        auto k = kruskalMinimumSpanningTree(*g);
        CHECK(p.exists);
        CHECK(k.exists);
        CHECK(p.totalCost == k.totalCost);
        delete g;
    }

    static void testComponents() {
        DenseGraph<int, int> g(false);
        for (int i = 0; i < 6; ++i) g.addVertex(i);
        g.addEdge(0, 1, 1);
        g.addEdge(1, 2, 1);
        g.addEdge(3, 4, 1);

        auto comps = findConnectedComponents(g);
        CHECK(comps.Length() == 3);
    }

    static void testTopoSort() {
        auto* g = generateDirectedAcyclicGraph<SparseGraph, int, int>(10, 7);
        auto order = topologicalSortDAG(*g);
        CHECK(order.Length() == 10);

        lab2::ArraySequence<std::size_t> pos;
        std::size_t S = 0;
        g->forEachVertex([&](std::size_t id) { if (id + 1 > S) S = id + 1; });
        for (std::size_t i = 0; i < S; ++i) pos.Append(0);
        for (std::size_t i = 0; i < order.Length(); ++i)
            pos.Set(order.Get(i), i);

        bool ok = true;
        g->forEachEdge([&](std::size_t u, std::size_t v, const int&) {
            if (pos.Get(u) >= pos.Get(v)) ok = false;
            });
        CHECK(ok);
        delete g;
    }

    static void testTopoSortCycle() {
        DenseGraph<int, int> g(true);
        for (int i = 0; i < 3; ++i) g.addVertex(i);
        g.addEdge(0, 1, 1);
        g.addEdge(1, 2, 1);
        g.addEdge(2, 0, 1);

        bool thrown = false;
        try {
            topologicalSortDAG(g);
        }
        catch (const std::runtime_error&) {
            thrown = true;
        }
        CHECK(thrown);
    }

    int runAllTests() {
        g_failures = 0;

        testArraySequence();
        testAvl();
        testAvlForEach();
        testPriorityQueue();
        testDenseGraph();
        testSparseGraph();
        testDenseSparseEquivalence();
        testDijkstra();
        testBellmanFordNegativeCycle();
        testPrimKruskal();
        testComponents();
        testTopoSort();
        testTopoSortCycle();

        return g_failures;
    }

} // namespace lab3