#pragma once

#include "Graph.h"
#include "Algorithms.h"
#include "Sequence.h"

#include <iomanip>
#include <iostream>
#include <limits>
#include <string>

namespace lab3 {

    // ================== Graph data ==================

    template<typename D, typename W>
    void printVertices(const IGraph<D, W>& g) {
        std::cout << "Vertices (" << g.vertexCount() << "):\n";
        g.forEachVertex([&](std::size_t id) {
            std::cout << "  [" << std::setw(3) << id << "]  data=" << g.getVertexData(id) << "\n";
            });
    }

    template<typename D, typename W>
    void printEdges(const IGraph<D, W>& g) {
        std::cout << "Edges (" << g.edgeCount() << "):\n";
        g.forEachEdge([&](std::size_t u, std::size_t v, const W& w) {
            std::cout << "  [" << std::setw(3) << u << "]";
            if (g.isDirected())
                std::cout << " --(" << std::setw(4) << w << ")-> ";
            else
                std::cout << " --(" << std::setw(4) << w << ")--  ";
            std::cout << "[" << std::setw(3) << v << "]\n";
            });
    }

    template<typename D, typename W>
    void printAdjacencyList(const IGraph<D, W>& g) {
        std::cout << "Adjacency lists:\n";
        g.forEachVertex([&](std::size_t id) {
            std::cout << "  [" << std::setw(3) << id << "]:";
            bool any = false;
            g.forEachNeighbor(id, [&](std::size_t v, const W& w) {
                std::cout << "  " << v << "(" << w << ")";
                any = true;
                });
            if (!any) std::cout << "  (no neighbors)";
            std::cout << "\n";
            });
    }

    template<typename D, typename W>
    void printAdjacencyMatrix(const IGraph<D, W>& g) {
        lab2::ArraySequence<std::size_t> ids;
        g.forEachVertex([&](std::size_t id) { ids.Append(id); });

        if (ids.Length() == 0) { std::cout << "  (empty)\n"; return; }
        if (ids.Length() > 15) {
            std::cout << "  (graph is large - " << ids.Length()
                << " vertices, matrix not shown)\n";
            return;
        }

        std::cout << "Adjacency matrix ('.' = no edge):\n";
        std::cout << "     ";
        for (std::size_t j = 0; j < ids.Length(); ++j)
            std::cout << std::setw(5) << ids.Get(j);
        std::cout << "\n";

        for (std::size_t i = 0; i < ids.Length(); ++i) {
            std::cout << std::setw(4) << ids.Get(i) << " [";
            for (std::size_t j = 0; j < ids.Length(); ++j) {
                std::size_t u = ids.Get(i), v = ids.Get(j);
                if (g.hasEdge(u, v)) std::cout << std::setw(5) << g.getEdgeWeight(u, v);
                else                 std::cout << std::setw(5) << ".";
            }
            std::cout << " ]\n";
        }
    }

    template<typename D, typename W>
    void printGraph(const IGraph<D, W>& g) {
        std::cout << "\n+--------------------------------------------------+\n";
        std::cout << "|  Graph: " << (g.isDirected() ? "directed" : "undirected")
            << ",  V=" << g.vertexCount() << ",  E=" << g.edgeCount() << "\n";
        std::cout << "+--------------------------------------------------+\n";

        printVertices(g);
        printEdges(g);
        printAdjacencyList(g);
        printAdjacencyMatrix(g);
    }

    // ================== Result visualization ==================

    template<typename W>
    lab2::ArraySequence<std::size_t> reconstructPath(
        const ShortestPaths<W>& res, std::size_t source, std::size_t target) {

        lab2::ArraySequence<std::size_t> path;
        if (target == source) { path.Append(source); return path; }
        if (target >= res.hasPrev.Length() || !res.hasPrev.Get(target)) return path;

        std::size_t cur = target;
        std::size_t safety = 0;
        while (cur != source && safety < 10000) {
            path.Append(cur);
            if (!res.hasPrev.Get(cur)) return lab2::ArraySequence<std::size_t>();
            cur = res.prev.Get(cur);
            ++safety;
        }
        path.Append(source);

        lab2::ArraySequence<std::size_t> rev;
        for (std::size_t i = 0; i < path.Length(); ++i)
            rev.Append(path.Get(path.Length() - 1 - i));
        return rev;
    }

    template<typename D, typename W>
    void printShortestPaths(const ShortestPaths<W>& res, std::size_t source,
        const IGraph<D, W>& g) {
        W INF = std::numeric_limits<W>::max();
        std::cout << "Shortest distances from vertex [" << source << "]:\n";

        g.forEachVertex([&](std::size_t v) {
            if (v >= res.dist.Length()) return;
            std::cout << "  -> [" << std::setw(3) << v << "]  ";

            if (v != source && res.dist.Get(v) == INF) {
                std::cout << "unreachable\n";
                return;
            }
            std::cout << "dist=" << res.dist.Get(v);
            if (v != source) {
                auto path = reconstructPath(res, source, v);
                if (path.Length() > 0) {
                    std::cout << "   path: ";
                    for (std::size_t i = 0; i + 1 < path.Length(); ++i) {
                        std::size_t u = path.Get(i), t = path.Get(i + 1);
                        W w = g.getEdgeWeight(u, t);
                        std::cout << "[" << u << "]--(" << w << ")--> ";
                    }
                    std::cout << "[" << path.Get(path.Length() - 1) << "]";
                }
            }
            std::cout << "\n";
            });
    }

    template<typename W>
    void printMST(const MSTResult<W>& res) {
        if (!res.exists) {
            std::cout << "MST does NOT exist (graph is disconnected)\n";
            return;
        }
        std::cout << "Minimum spanning tree (" << res.edges.Length() << " edges):\n";
        for (std::size_t i = 0; i < res.edges.Length(); ++i) {
            std::cout << "  [" << res.edges.Get(i).from << "] --- ["
                << res.edges.Get(i).to << "]\n";
        }
        std::cout << "Total cost: " << res.totalCost << "\n";
    }

    inline void printComponents(
        const lab2::ArraySequence<lab2::ArraySequence<std::size_t>>& comps) {
        std::cout << "Connected components (" << comps.Length() << "):\n";
        for (std::size_t i = 0; i < comps.Length(); ++i) {
            std::cout << "  Component " << (i + 1) << "  { ";
            for (std::size_t j = 0; j < comps.Get(i).Length(); ++j) {
                if (j) std::cout << ", ";
                std::cout << comps.Get(i).Get(j);
            }
            std::cout << " }\n";
        }
    }

    inline void printTopoSort(const lab2::ArraySequence<std::size_t>& order) {
        std::cout << "Topological order (" << order.Length() << "):\n  ";
        for (std::size_t i = 0; i < order.Length(); ++i) {
            if (i) std::cout << "  ->  ";
            std::cout << "[" << order.Get(i) << "]";
        }
        std::cout << "\n";
    }

} // namespace lab3