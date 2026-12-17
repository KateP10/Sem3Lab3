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

    template<typename VertexData, typename EdgeWeight>
    void printVertices(const IGraph<VertexData, EdgeWeight>& graph) {
        std::cout << "Vertices (" << graph.vertexCount() << "):\n";
        graph.forEachVertex([&](std::size_t vertexId) {
            std::cout << "  [" << std::setw(3) << vertexId << "]  data="
                << graph.getVertexData(vertexId) << "\n";
            });
    }

    template<typename VertexData, typename EdgeWeight>
    void printEdges(const IGraph<VertexData, EdgeWeight>& graph) {
        std::cout << "Edges (" << graph.edgeCount() << "):\n";
        graph.forEachEdge([&](std::size_t fromVertexId,
            std::size_t toVertexId,
            const EdgeWeight& edgeWeight) {
                std::cout << "  [" << std::setw(3) << fromVertexId << "]";
                if (graph.isDirected())
                    std::cout << " --(" << std::setw(4) << edgeWeight << ")-> ";
                else
                    std::cout << " --(" << std::setw(4) << edgeWeight << ")--  ";
                std::cout << "[" << std::setw(3) << toVertexId << "]\n";
            });
    }

    template<typename VertexData, typename EdgeWeight>
    void printAdjacencyList(const IGraph<VertexData, EdgeWeight>& graph) {
        std::cout << "Adjacency lists:\n";
        graph.forEachVertex([&](std::size_t vertexId) {
            std::cout << "  [" << std::setw(3) << vertexId << "]:";
            bool hasNeighbor = false;
            graph.forEachNeighbor(vertexId,
                [&](std::size_t neighborVertexId, const EdgeWeight& edgeWeight) {
                    std::cout << "  " << neighborVertexId
                        << "(" << edgeWeight << ")";
                    hasNeighbor = true;
                });
            if (!hasNeighbor) std::cout << "  (no neighbors)";
            std::cout << "\n";
            });
    }

    template<typename VertexData, typename EdgeWeight>
    void printAdjacencyMatrix(const IGraph<VertexData, EdgeWeight>& graph) {
        lab2::ArraySequence<std::size_t> vertexIds;
        graph.forEachVertex([&](std::size_t vertexId) {
            vertexIds.Append(vertexId);
            });

        if (vertexIds.Length() == 0) {
            std::cout << "  (empty)\n";
            return;
        }
        if (vertexIds.Length() > 15) {
            std::cout << "  (graph is large - " << vertexIds.Length()
                << " vertices, matrix not shown)\n";
            return;
        }

        std::cout << "Adjacency matrix ('.' = no edge):\n";
        std::cout << "     ";
        for (std::size_t columnIndex = 0;
            columnIndex < vertexIds.Length(); ++columnIndex) {
            std::cout << std::setw(5) << vertexIds.Get(columnIndex);
        }
        std::cout << "\n";

        for (std::size_t rowIndex = 0;
            rowIndex < vertexIds.Length(); ++rowIndex) {
            std::cout << std::setw(4) << vertexIds.Get(rowIndex) << " [";

            for (std::size_t columnIndex = 0;
                columnIndex < vertexIds.Length(); ++columnIndex) {
                std::size_t fromVertexId = vertexIds.Get(rowIndex);
                std::size_t toVertexId = vertexIds.Get(columnIndex);

                if (graph.hasEdge(fromVertexId, toVertexId))
                    std::cout << std::setw(5)
                    << graph.getEdgeWeight(fromVertexId, toVertexId);
                else
                    std::cout << std::setw(5) << ".";
            }
            std::cout << " ]\n";
        }
    }

    template<typename VertexData, typename EdgeWeight>
    void printGraph(const IGraph<VertexData, EdgeWeight>& graph) {
        std::cout << "\n+--------------------------------------------------+\n";
        std::cout << "|  Graph: "
            << (graph.isDirected() ? "directed" : "undirected")
            << ",  V=" << graph.vertexCount()
            << ",  E=" << graph.edgeCount() << "\n";
        std::cout << "+--------------------------------------------------+\n";

        printVertices(graph);
        printEdges(graph);
        printAdjacencyList(graph);
        printAdjacencyMatrix(graph);
    }

    // ================== Result visualization ==================

    // Восстановление пути по массиву previousVertices (Maybe<size_t>).
    // previousVertices[v].hasValue == false -> предыдущей нет
    // (источник, либо вершина недостижима).
    template<typename EdgeWeight>
    lab2::ArraySequence<std::size_t> reconstructShortestPath(
        const ShortestPaths<EdgeWeight>& shortestPathsResult,
        std::size_t sourceVertexId,
        std::size_t targetVertexId) {

        lab2::ArraySequence<std::size_t> pathVertices;

        if (targetVertexId == sourceVertexId) {
            pathVertices.Append(sourceVertexId);
            return pathVertices;
        }

        if (targetVertexId >= shortestPathsResult.previousVertices.Length() ||
            !shortestPathsResult.previousVertices.Get(targetVertexId).hasValue) {
            return pathVertices;
        }

        std::size_t currentVertexId = targetVertexId;
        std::size_t safetyCounter = 0;

        while (currentVertexId != sourceVertexId && safetyCounter < 10000) {
            pathVertices.Append(currentVertexId);

            const auto& previousEntry =
                shortestPathsResult.previousVertices.Get(currentVertexId);

            if (!previousEntry.hasValue)
                return lab2::ArraySequence<std::size_t>();

            currentVertexId = previousEntry.storedValue;
            ++safetyCounter;
        }
        pathVertices.Append(sourceVertexId);

        lab2::ArraySequence<std::size_t> reversedPathVertices;
        for (std::size_t pathIndex = 0;
            pathIndex < pathVertices.Length(); ++pathIndex) {
            reversedPathVertices.Append(
                pathVertices.Get(pathVertices.Length() - 1 - pathIndex));
        }
        return reversedPathVertices;
    }

    template<typename VertexData, typename EdgeWeight>
    void printShortestPaths(
        const ShortestPaths<EdgeWeight>& shortestPathsResult,
        std::size_t sourceVertexId,
        const IGraph<VertexData, EdgeWeight>& graph) {

        EdgeWeight infinity = std::numeric_limits<EdgeWeight>::max();
        std::cout << "Shortest distances from vertex ["
            << sourceVertexId << "]:\n";

        graph.forEachVertex([&](std::size_t vertexId) {
            if (vertexId >= shortestPathsResult.distances.Length()) return;

            std::cout << "  -> [" << std::setw(3) << vertexId << "]  ";

            if (vertexId != sourceVertexId &&
                shortestPathsResult.distances.Get(vertexId) == infinity) {
                std::cout << "unreachable\n";
                return;
            }

            std::cout << "dist="
                << shortestPathsResult.distances.Get(vertexId);

            if (vertexId != sourceVertexId) {
                auto pathVertices = reconstructShortestPath(
                    shortestPathsResult, sourceVertexId, vertexId);

                if (pathVertices.Length() > 0) {
                    std::cout << "   path: ";
                    for (std::size_t pathIndex = 0;
                        pathIndex + 1 < pathVertices.Length(); ++pathIndex) {
                        std::size_t fromVertexId = pathVertices.Get(pathIndex);
                        std::size_t toVertexId =
                            pathVertices.Get(pathIndex + 1);
                        EdgeWeight edgeWeight =
                            graph.getEdgeWeight(fromVertexId, toVertexId);

                        std::cout << "[" << fromVertexId << "]--("
                            << edgeWeight << ")--> ";
                    }
                    std::cout << "["
                        << pathVertices.Get(pathVertices.Length() - 1)
                        << "]";
                }
            }
            std::cout << "\n";
            });
    }

    template<typename EdgeWeight>
    void printMST(const MSTResult<EdgeWeight>& mstResult) {
        if (!mstResult.exists) {
            std::cout << "MST does NOT exist (graph is disconnected)\n";
            return;
        }

        std::cout << "Minimum spanning tree ("
            << mstResult.treeEdges.Length() << " edges):\n";

        for (std::size_t edgeIndex = 0;
            edgeIndex < mstResult.treeEdges.Length(); ++edgeIndex) {
            const EdgeKey& currentEdge = mstResult.treeEdges.Get(edgeIndex);
            std::cout << "  [" << currentEdge.fromVertexId << "] --- ["
                << currentEdge.toVertexId << "]\n";
        }
        std::cout << "Total cost: " << mstResult.totalCost << "\n";
    }

    inline void printComponents(
        const lab2::ArraySequence<lab2::ArraySequence<std::size_t>>& components) {

        std::cout << "Connected components (" << components.Length() << "):\n";

        for (std::size_t componentIndex = 0;
            componentIndex < components.Length(); ++componentIndex) {

            std::cout << "  Component " << (componentIndex + 1) << "  { ";

            const auto& currentComponent = components.Get(componentIndex);
            for (std::size_t vertexIndex = 0;
                vertexIndex < currentComponent.Length(); ++vertexIndex) {
                if (vertexIndex) std::cout << ", ";
                std::cout << currentComponent.Get(vertexIndex);
            }
            std::cout << " }\n";
        }
    }

    inline void printTopoSort(
        const lab2::ArraySequence<std::size_t>& sortedOrder) {

        std::cout << "Topological order (" << sortedOrder.Length() << "):\n  ";

        for (std::size_t positionIndex = 0;
            positionIndex < sortedOrder.Length(); ++positionIndex) {
            if (positionIndex) std::cout << "  ->  ";
            std::cout << "[" << sortedOrder.Get(positionIndex) << "]";
        }
        std::cout << "\n";
    }

} // namespace lab3