#pragma once

#include "Graph.h"
#include "PriorityQueue.h"
#include "Sequence.h"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>

namespace lab3 {

    // ================= DSU =================
    class DSU {
        lab2::ArraySequence<int> parentIndices_, ranks_;
    public:
        explicit DSU(std::size_t elementCount) {
            for (std::size_t elementIndex = 0;
                elementIndex < elementCount; ++elementIndex) {
                parentIndices_.Append(static_cast<int>(elementIndex));
                ranks_.Append(0);
            }
        }

        int findRoot(int element) {
            while (parentIndices_.Get(element) != element) {
                parentIndices_.Set(
                    element,
                    parentIndices_.Get(parentIndices_.Get(element)));
                element = parentIndices_.Get(element);
            }
            return element;
        }

        bool uniteSets(int firstElement, int secondElement) {
            firstElement = findRoot(firstElement);
            secondElement = findRoot(secondElement);
            if (firstElement == secondElement) return false;

            if (ranks_.Get(firstElement) < ranks_.Get(secondElement))
                std::swap(firstElement, secondElement);

            parentIndices_.Set(secondElement, firstElement);

            if (ranks_.Get(firstElement) == ranks_.Get(secondElement))
                ranks_.Set(firstElement, ranks_.Get(firstElement) + 1);

            return true;
        }
    };

    // ================= ShortestPaths =================
    //previousVertices[v]:
    //  hasValue == true  -> предыдущая вершина в кратчайшем пути есть (storedValue — её id)
    //  hasValue == false -> предыдущей нет (источник или недостижимая вершина)
    template<typename Weight>
    struct ShortestPaths {
        lab2::ArraySequence<Weight>                   distances;
        lab2::ArraySequence<lab2::Maybe<std::size_t>> previousVertices;
        bool                                          hasNegativeCycle = false;
    };

    namespace detail {

        template<typename Data, typename Weight>
        std::size_t findMaximumVertexId(const IGraph<Data, Weight>& graph) {
            std::size_t maximumId = 0;
            bool hasAnyVertex = false;
            graph.forEachVertex([&](std::size_t vertexId) {
                if (!hasAnyVertex || vertexId > maximumId) {
                    maximumId = vertexId;
                    hasAnyVertex = true;
                }
                });
            return hasAnyVertex ? maximumId : 0;
        }

        template<typename Weight>
        Weight infinityForWeight() {
            return std::numeric_limits<Weight>::max();
        }

    } // namespace detail

    // ================= Dijkstra =================
    template<typename Data, typename Weight>
    ShortestPaths<Weight> dijkstraShortestPaths(
        const IGraph<Data, Weight>& graph,
        std::size_t sourceVertex) {

        if (!graph.hasVertex(sourceVertex))
            throw std::invalid_argument("Dijkstra: source missing");

        std::size_t arraySize = detail::findMaximumVertexId(graph) + 1;
        Weight infinity = detail::infinityForWeight<Weight>();

        ShortestPaths<Weight> result;
        for (std::size_t vertexIndex = 0;
            vertexIndex < arraySize; ++vertexIndex) {
            result.distances.Append(infinity);
            result.previousVertices.Append(lab2::Maybe<std::size_t>{});
        }
        result.distances.Set(sourceVertex, Weight{});

        lab2::PriorityQueue<std::size_t, Weight> priorityQueue;
        priorityQueue.Enqueue(sourceVertex, Weight{});

        while (!priorityQueue.Empty()) {
            std::size_t currentVertex = priorityQueue.Dequeue();

            graph.forEachNeighbor(currentVertex,
                [&](std::size_t neighborVertex, const Weight& edgeWeight) {

                    Weight distanceToCurrent = result.distances.Get(currentVertex);
                    if (distanceToCurrent == infinity) return;

                    Weight newDistance = distanceToCurrent + edgeWeight;

                    if (newDistance < result.distances.Get(neighborVertex)) {
                        result.distances.Set(neighborVertex, newDistance);
                        result.previousVertices.Set(
                            neighborVertex,
                            lab2::Maybe<std::size_t>{ true, currentVertex });
                        priorityQueue.Enqueue(neighborVertex, newDistance);
                    }
                });
        }
        return result;
    }

    // ================= Bellman-Ford =================
    template<typename Data, typename Weight>
    ShortestPaths<Weight> bellmanFordShortestPaths(
        const IGraph<Data, Weight>& graph,
        std::size_t sourceVertex) {

        if (!graph.hasVertex(sourceVertex))
            throw std::invalid_argument("BellmanFord: source missing");

        std::size_t arraySize = detail::findMaximumVertexId(graph) + 1;
        Weight infinity = detail::infinityForWeight<Weight>();

        ShortestPaths<Weight> result;
        for (std::size_t vertexIndex = 0;
            vertexIndex < arraySize; ++vertexIndex) {
            result.distances.Append(infinity);
            result.previousVertices.Append(lab2::Maybe<std::size_t>{});
        }
        result.distances.Set(sourceVertex, Weight{});

        struct Edge {
            std::size_t fromVertex;
            std::size_t toVertex;
            Weight weight;
        };
        lab2::ArraySequence<Edge> edgeList;
        graph.forEachEdge([&](std::size_t fromVertex, std::size_t toVertex,
            const Weight& weight) {
                edgeList.Append({ fromVertex, toVertex, weight });
                if (!graph.isDirected())
                    edgeList.Append({ toVertex, fromVertex, weight });
            });

        std::size_t vertexCount = graph.vertexCount();

        for (std::size_t iteration = 0;
            iteration + 1 < vertexCount; ++iteration) {
            bool wasChanged = false;

            for (std::size_t edgeIndex = 0;
                edgeIndex < edgeList.Length(); ++edgeIndex) {
                const Edge& edge = edgeList.Get(edgeIndex);
                Weight distanceToFrom = result.distances.Get(edge.fromVertex);
                if (distanceToFrom == infinity) continue;

                Weight newDistance = distanceToFrom + edge.weight;
                if (newDistance < result.distances.Get(edge.toVertex)) {
                    result.distances.Set(edge.toVertex, newDistance);
                    result.previousVertices.Set(
                        edge.toVertex,
                        lab2::Maybe<std::size_t>{ true, edge.fromVertex });
                    wasChanged = true;
                }
            }
            if (!wasChanged) break;
        }

        for (std::size_t edgeIndex = 0;
            edgeIndex < edgeList.Length(); ++edgeIndex) {
            const Edge& edge = edgeList.Get(edgeIndex);
            Weight distanceToFrom = result.distances.Get(edge.fromVertex);
            if (distanceToFrom == infinity) continue;

            if (distanceToFrom + edge.weight <
                result.distances.Get(edge.toVertex)) {
                result.hasNegativeCycle = true;
                break;
            }
        }
        return result;
    }

    // ================= MSTResult =================
    template<typename Weight>
    struct MSTResult {
        lab2::ArraySequence<EdgeKey> treeEdges;
        Weight totalCost{};
        bool exists = true;
    };

    // ================= Prim =================
    template<typename Data, typename Weight>
    MSTResult<Weight> primMinimumSpanningTree(
        const IGraph<Data, Weight>& graph) {

        if (graph.isDirected())
            throw std::invalid_argument("Prim: needs undirected graph");

        MSTResult<Weight> result;
        if (graph.vertexCount() == 0) return result;

        std::size_t startVertex = 0;
        bool startFound = false;
        graph.forEachVertex([&](std::size_t vertexId) {
            if (!startFound) { startVertex = vertexId; startFound = true; }
            });
        if (!startFound) return result;

        std::size_t arraySize = detail::findMaximumVertexId(graph) + 1;
        Weight infinity = detail::infinityForWeight<Weight>();

        lab2::ArraySequence<Weight>      bestEdgeWeight;
        lab2::ArraySequence<std::size_t> parentVertex;
        lab2::ArraySequence<bool>        isInTree;

        for (std::size_t vertexIndex = 0;
            vertexIndex < arraySize; ++vertexIndex) {
            bestEdgeWeight.Append(infinity);
            parentVertex.Append(0);
            isInTree.Append(false);
        }
        bestEdgeWeight.Set(startVertex, Weight{});

        lab2::PriorityQueue<std::size_t, Weight> priorityQueue;
        priorityQueue.Enqueue(startVertex, Weight{});

        while (!priorityQueue.Empty()) {
            std::size_t currentVertex = priorityQueue.Dequeue();
            if (isInTree.Get(currentVertex)) continue;
            isInTree.Set(currentVertex, true);

            graph.forEachNeighbor(currentVertex,
                [&](std::size_t neighborVertex, const Weight& edgeWeight) {
                    if (!isInTree.Get(neighborVertex) &&
                        edgeWeight < bestEdgeWeight.Get(neighborVertex)) {
                        bestEdgeWeight.Set(neighborVertex, edgeWeight);
                        parentVertex.Set(neighborVertex, currentVertex);
                        priorityQueue.Enqueue(neighborVertex, edgeWeight);
                    }
                });
        }

        bool allVerticesVisited = true;
        graph.forEachVertex([&](std::size_t vertexId) {
            if (!isInTree.Get(vertexId)) allVerticesVisited = false;
            });
        if (!allVerticesVisited) {
            result.exists = false;
            return result;
        }

        graph.forEachVertex([&](std::size_t vertexId) {
            if (vertexId == startVertex) return;
            std::size_t parentOfVertex = parentVertex.Get(vertexId);
            result.treeEdges.Append(EdgeKey{ parentOfVertex, vertexId });
            result.totalCost = result.totalCost + bestEdgeWeight.Get(vertexId);
            });
        return result;
    }

    // ================= Kruskal =================
    template<typename Data, typename Weight>
    MSTResult<Weight> kruskalMinimumSpanningTree(
        const IGraph<Data, Weight>& graph) {

        if (graph.isDirected())
            throw std::invalid_argument("Kruskal: needs undirected graph");

        MSTResult<Weight> result;

        struct Edge {
            Weight weight;
            EdgeKey key;
        };

        std::size_t edgeCount = 0;
        graph.forEachEdge([&edgeCount](std::size_t, std::size_t, const Weight&) {
            ++edgeCount;
            });

        Edge* sortedEdges = new Edge[edgeCount];
        std::size_t edgeIndex = 0;
        graph.forEachEdge([&](std::size_t fromVertex, std::size_t toVertex,
            const Weight& weight) {
                sortedEdges[edgeIndex++] =
                    Edge{ weight, EdgeKey{ fromVertex, toVertex } };
            });

        std::sort(sortedEdges, sortedEdges + edgeCount,
            [](const Edge& firstEdge, const Edge& secondEdge) {
                return firstEdge.weight < secondEdge.weight;
            });

        DSU disjointSetUnion(graph.vertexCount());
        result.totalCost = Weight{};

        for (std::size_t currentEdgeIndex = 0;
            currentEdgeIndex < edgeCount; ++currentEdgeIndex) {

            const EdgeKey& currentEdge = sortedEdges[currentEdgeIndex].key;

            if (disjointSetUnion.uniteSets(
                static_cast<int>(currentEdge.fromVertexId),
                static_cast<int>(currentEdge.toVertexId))) {
                result.treeEdges.Append(currentEdge);
                result.totalCost =
                    result.totalCost + sortedEdges[currentEdgeIndex].weight;
            }
        }
        delete[] sortedEdges;

        if (result.treeEdges.Length() + 1 != graph.vertexCount() &&
            graph.vertexCount() > 0)
            result.exists = false;
        return result;
    }

    // ================= Connected components =================
    template<typename Data, typename Weight>
    lab2::ArraySequence<lab2::ArraySequence<std::size_t>>
        findConnectedComponents(const IGraph<Data, Weight>& graph) {

        if (graph.isDirected())
            throw std::invalid_argument("Components: needs undirected graph");

        lab2::ArraySequence<lab2::ArraySequence<std::size_t>> components;
        std::size_t arraySize = detail::findMaximumVertexId(graph) + 1;

        lab2::ArraySequence<bool> isVisited;
        for (std::size_t vertexIndex = 0;
            vertexIndex < arraySize; ++vertexIndex)
            isVisited.Append(false);

        graph.forEachVertex([&](std::size_t startVertex) {
            if (isVisited.Get(startVertex)) return;

            lab2::ArraySequence<std::size_t> component;
            lab2::ArraySequence<std::size_t> bfsQueue;
            bfsQueue.Append(startVertex);
            isVisited.Set(startVertex, true);

            for (std::size_t queueHead = 0;
                queueHead < bfsQueue.Length(); ++queueHead) {
                std::size_t currentVertex = bfsQueue.Get(queueHead);
                component.Append(currentVertex);

                graph.forEachNeighbor(currentVertex,
                    [&](std::size_t neighborVertex, const Weight&) {
                        if (!isVisited.Get(neighborVertex)) {
                            isVisited.Set(neighborVertex, true);
                            bfsQueue.Append(neighborVertex);
                        }
                    });
            }
            components.Append(std::move(component));
            });
        return components;
    }

    // ================= Topological sort =================
    template<typename Data, typename Weight>
    lab2::ArraySequence<std::size_t>
        topologicalSortDAG(const IGraph<Data, Weight>& graph) {

        if (!graph.isDirected())
            throw std::invalid_argument("TopoSort: needs directed graph");

        std::size_t arraySize = detail::findMaximumVertexId(graph) + 1;
        lab2::ArraySequence<int> incomingDegree;
        for (std::size_t vertexIndex = 0;
            vertexIndex < arraySize; ++vertexIndex)
            incomingDegree.Append(0);

        graph.forEachEdge([&](std::size_t, std::size_t toVertex, const Weight&) {
            incomingDegree.Set(toVertex, incomingDegree.Get(toVertex) + 1);
            });

        lab2::ArraySequence<std::size_t> zeroInDegreeQueue;
        graph.forEachVertex([&](std::size_t vertexId) {
            if (incomingDegree.Get(vertexId) == 0)
                zeroInDegreeQueue.Append(vertexId);
            });

        lab2::ArraySequence<std::size_t> sortedOrder;
        for (std::size_t queueHead = 0;
            queueHead < zeroInDegreeQueue.Length(); ++queueHead) {
            std::size_t currentVertex = zeroInDegreeQueue.Get(queueHead);
            sortedOrder.Append(currentVertex);

            graph.forEachNeighbor(currentVertex,
                [&](std::size_t neighborVertex, const Weight&) {
                    incomingDegree.Set(neighborVertex,
                        incomingDegree.Get(neighborVertex) - 1);
                    if (incomingDegree.Get(neighborVertex) == 0)
                        zeroInDegreeQueue.Append(neighborVertex);
                });
        }

        if (sortedOrder.Length() != graph.vertexCount())
            throw std::runtime_error("TopoSort: cycle detected");
        return sortedOrder;
    }

} // namespace lab3