#pragma once

#include "Sequence.h"   //ArraySequence<T>, Maybe<T>, базовый Sequence<T>
#include "AvlTree.h"    //AvlTree<K, V>

#include <cstddef>
#include <functional>
#include <limits>
#include <stdexcept>

namespace lab3 {

    // ================= IGraph =================
    template<typename VertexData, typename EdgeWeight>
    class IGraph {
    public:
        virtual ~IGraph() = default;

        virtual std::size_t addVertex(const VertexData& vertexData) = 0;
        virtual bool hasVertex(std::size_t vertexId) const = 0;
        virtual const VertexData& getVertexData(std::size_t vertexId) const = 0;
        virtual void removeVertex(std::size_t vertexId) = 0;

        virtual void addEdge(std::size_t fromVertexId,
            std::size_t toVertexId,
            const EdgeWeight& edgeWeight) = 0;
        virtual bool hasEdge(std::size_t fromVertexId,
            std::size_t toVertexId) const = 0;
        virtual EdgeWeight getEdgeWeight(std::size_t fromVertexId,
            std::size_t toVertexId) const = 0;
        virtual void removeEdge(std::size_t fromVertexId,
            std::size_t toVertexId) = 0;

        virtual void forEachNeighbor(
            std::size_t vertexId,
            const std::function<void(std::size_t, const EdgeWeight&)>& neighborCallback
        ) const = 0;

        virtual void forEachVertex(
            const std::function<void(std::size_t)>& vertexCallback
        ) const = 0;

        virtual void forEachEdge(
            const std::function<void(std::size_t, std::size_t, const EdgeWeight&)>& edgeCallback
        ) const = 0;

        virtual std::size_t vertexCount() const = 0;
        virtual std::size_t edgeCount() const = 0;
        virtual bool isDirected() const = 0;
    };

    // ================= DenseGraph =================
    template<typename VertexData, typename EdgeWeight>
    class DenseGraph : public IGraph<VertexData, EdgeWeight> {

        lab2::ArraySequence<VertexData> vertexDataList_;
        lab2::ArraySequence<lab2::Maybe<EdgeWeight>> adjacencyMatrix_;
        lab2::ArraySequence<bool> isVertexAlive_;

        std::size_t matrixDimension_ = 0;
        std::size_t aliveVertexCount_ = 0;
        bool isDirected_;

        std::size_t matrixIndex(std::size_t fromVertexId,
            std::size_t toVertexId) const {
            return fromVertexId * matrixDimension_ + toVertexId;
        }

        // ѕуста€ €чейка Ч Maybe с hasValue = false
        static lab2::Maybe<EdgeWeight> emptyCell() {
            return lab2::Maybe<EdgeWeight>{};
        }

        // ячейка с ребром
        static lab2::Maybe<EdgeWeight> cellWithEdge(const EdgeWeight& edgeWeight) {
            return lab2::Maybe<EdgeWeight>{ true, edgeWeight };
        }

    public:
        explicit DenseGraph(bool directed) : isDirected_(directed) {}

        std::size_t addVertex(const VertexData& vertexData) override {
            std::size_t newDimension = matrixDimension_ + 1;

            lab2::ArraySequence<lab2::Maybe<EdgeWeight>> newMatrix;
            newMatrix.Reserve(newDimension * newDimension);
            for (std::size_t cellIndex = 0;
                cellIndex < newDimension * newDimension; ++cellIndex) {
                newMatrix.Append(emptyCell());
            }

            for (std::size_t rowIndex = 0; rowIndex < matrixDimension_; ++rowIndex) {
                for (std::size_t columnIndex = 0;
                    columnIndex < matrixDimension_; ++columnIndex) {
                    // было: newMatrix.Get(rowIndex * newDimension + columnIndex) = ...
                    newMatrix.Set(
                        rowIndex * newDimension + columnIndex,
                        adjacencyMatrix_.Get(rowIndex * matrixDimension_ + columnIndex));
                }
            }

            adjacencyMatrix_ = std::move(newMatrix);
            vertexDataList_.Append(vertexData);
            isVertexAlive_.Append(true);
            ++aliveVertexCount_;
            return matrixDimension_++;
        }

        bool hasVertex(std::size_t vertexId) const override {
            return vertexId < matrixDimension_ && isVertexAlive_.Get(vertexId);
        }

        const VertexData& getVertexData(std::size_t vertexId) const override {
            if (!hasVertex(vertexId))
                throw std::out_of_range("DenseGraph: no vertex");
            return vertexDataList_.Get(vertexId);
        }

        void removeVertex(std::size_t vertexId) override {
            if (!hasVertex(vertexId)) return;

            // было: isVertexAlive_.Get(vertexId) = false;
            isVertexAlive_.Set(vertexId, false);
            --aliveVertexCount_;

            for (std::size_t otherVertexId = 0;
                otherVertexId < matrixDimension_; ++otherVertexId) {
                // было: adjacencyMatrix_.Get(...).hasValue = false;
                adjacencyMatrix_.Set(matrixIndex(vertexId, otherVertexId), emptyCell());
                adjacencyMatrix_.Set(matrixIndex(otherVertexId, vertexId), emptyCell());
            }
        }

        void addEdge(std::size_t fromVertexId,
            std::size_t toVertexId,
            const EdgeWeight& edgeWeight) override {
            if (!hasVertex(fromVertexId) || !hasVertex(toVertexId))
                throw std::invalid_argument("DenseGraph: vertex missing");

            // было: adjacencyMatrix_.Get(...) = { true, edgeWeight };
            adjacencyMatrix_.Set(matrixIndex(fromVertexId, toVertexId),
                cellWithEdge(edgeWeight));

            if (!isDirected_)
                adjacencyMatrix_.Set(matrixIndex(toVertexId, fromVertexId),
                    cellWithEdge(edgeWeight));
        }

        bool hasEdge(std::size_t fromVertexId,
            std::size_t toVertexId) const override {
            if (!hasVertex(fromVertexId) || !hasVertex(toVertexId)) return false;
            return adjacencyMatrix_.Get(matrixIndex(fromVertexId, toVertexId)).hasValue;
        }

        EdgeWeight getEdgeWeight(std::size_t fromVertexId,
            std::size_t toVertexId) const override {
            if (!hasEdge(fromVertexId, toVertexId))
                throw std::out_of_range("DenseGraph: no edge");
            return adjacencyMatrix_.Get(matrixIndex(fromVertexId, toVertexId)).storedValue;
        }

        void removeEdge(std::size_t fromVertexId,
            std::size_t toVertexId) override {
            if (!hasVertex(fromVertexId) || !hasVertex(toVertexId)) return;

            // было: adjacencyMatrix_.Get(...).hasValue = false;
            adjacencyMatrix_.Set(matrixIndex(fromVertexId, toVertexId), emptyCell());
            if (!isDirected_)
                adjacencyMatrix_.Set(matrixIndex(toVertexId, fromVertexId), emptyCell());
        }

        void forEachNeighbor(
            std::size_t vertexId,
            const std::function<void(std::size_t, const EdgeWeight&)>& neighborCallback
        ) const override {
            for (std::size_t neighborVertexId = 0;
                neighborVertexId < matrixDimension_; ++neighborVertexId) {

                if (!isVertexAlive_.Get(neighborVertexId)) continue;

                const auto& matrixCell =
                    adjacencyMatrix_.Get(matrixIndex(vertexId, neighborVertexId));

                if (matrixCell.hasValue)
                    neighborCallback(neighborVertexId, matrixCell.storedValue);
            }
        }

        void forEachVertex(
            const std::function<void(std::size_t)>& vertexCallback
        ) const override {
            for (std::size_t vertexId = 0;
                vertexId < matrixDimension_; ++vertexId) {
                if (isVertexAlive_.Get(vertexId))
                    vertexCallback(vertexId);
            }
        }

        void forEachEdge(
            const std::function<void(std::size_t, std::size_t, const EdgeWeight&)>& edgeCallback
        ) const override {
            for (std::size_t fromVertexId = 0;
                fromVertexId < matrixDimension_; ++fromVertexId) {

                if (!isVertexAlive_.Get(fromVertexId)) continue;

                for (std::size_t toVertexId = 0;
                    toVertexId < matrixDimension_; ++toVertexId) {

                    if (!isVertexAlive_.Get(toVertexId)) continue;
                    if (!isDirected_ && fromVertexId >= toVertexId) continue;

                    const auto& matrixCell =
                        adjacencyMatrix_.Get(matrixIndex(fromVertexId, toVertexId));

                    if (matrixCell.hasValue)
                        edgeCallback(fromVertexId, toVertexId, matrixCell.storedValue);
                }
            }
        }

        std::size_t vertexCount() const override {
            return aliveVertexCount_;
        }

        std::size_t edgeCount() const override {
            std::size_t edgeTotal = 0;

            for (std::size_t fromVertexId = 0;
                fromVertexId < matrixDimension_; ++fromVertexId) {

                if (!isVertexAlive_.Get(fromVertexId)) continue;

                for (std::size_t toVertexId = 0;
                    toVertexId < matrixDimension_; ++toVertexId) {

                    if (!isVertexAlive_.Get(toVertexId)) continue;
                    if (!isDirected_ && fromVertexId >= toVertexId) continue;

                    if (adjacencyMatrix_.Get(
                        matrixIndex(fromVertexId, toVertexId)).hasValue) {
                        ++edgeTotal;
                    }
                }
            }
            return edgeTotal;
        }

        bool isDirected() const override { return isDirected_; }
    };

    // ================= SparseGraph =================
    struct EdgeKey {
        std::size_t fromVertexId = 0;
        std::size_t toVertexId = 0;

        bool operator<(const EdgeKey& otherKey) const {
            return fromVertexId != otherKey.fromVertexId
                ? fromVertexId < otherKey.fromVertexId
                : toVertexId < otherKey.toVertexId;
        }
    };

    template<typename VertexData, typename EdgeWeight>
    class SparseGraph : public IGraph<VertexData, EdgeWeight> {

        lab2::AvlTree<std::size_t, VertexData> vertexDataTree_;
        lab2::AvlTree<EdgeKey, EdgeWeight> edgeWeightTree_;
        std::size_t nextVertexId_ = 0;
        bool isDirected_;

    public:
        explicit SparseGraph(bool directed) : isDirected_(directed) {}

        std::size_t addVertex(const VertexData& vertexData) override {
            std::size_t vertexId = nextVertexId_++;
            vertexDataTree_.insert(vertexId, vertexData);
            return vertexId;
        }

        bool hasVertex(std::size_t vertexId) const override {
            return vertexDataTree_.contains(vertexId);
        }

        const VertexData& getVertexData(std::size_t vertexId) const override {
            const VertexData* foundVertexData = vertexDataTree_.find(vertexId);
            if (!foundVertexData)
                throw std::out_of_range("SparseGraph: no vertex");
            return *foundVertexData;
        }

        static bool isIncident(const EdgeKey& edgeKey, std::size_t vertexId) {
            return edgeKey.fromVertexId == vertexId ||
                edgeKey.toVertexId == vertexId;
        }

        void removeVertex(std::size_t vertexId) override {
            if (!hasVertex(vertexId)) return;

            vertexDataTree_.erase(vertexId);

            lab2::ArraySequence<EdgeKey> incidentEdges;
            edgeWeightTree_.forEach(
                [&incidentEdges, vertexId](const EdgeKey& edgeKey, const EdgeWeight&) {
                    if (isIncident(edgeKey, vertexId))
                        incidentEdges.Append(edgeKey);
                });

            for (std::size_t edgeIndex = 0;
                edgeIndex < incidentEdges.Length(); ++edgeIndex) {
                edgeWeightTree_.erase(incidentEdges.Get(edgeIndex));
            }
        }

        void addEdge(std::size_t fromVertexId,
            std::size_t toVertexId,
            const EdgeWeight& edgeWeight) override {
            if (!hasVertex(fromVertexId) || !hasVertex(toVertexId))
                throw std::invalid_argument("SparseGraph: vertex missing");

            edgeWeightTree_.insert({ fromVertexId, toVertexId }, edgeWeight);
            if (!isDirected_)
                edgeWeightTree_.insert({ toVertexId, fromVertexId }, edgeWeight);
        }

        bool hasEdge(std::size_t fromVertexId,
            std::size_t toVertexId) const override {
            if (!hasVertex(fromVertexId) || !hasVertex(toVertexId)) return false;
            return edgeWeightTree_.contains({ fromVertexId, toVertexId });
        }

        EdgeWeight getEdgeWeight(std::size_t fromVertexId,
            std::size_t toVertexId) const override {
            const EdgeWeight* foundEdgeWeight =
                edgeWeightTree_.find({ fromVertexId, toVertexId });
            if (!foundEdgeWeight)
                throw std::out_of_range("SparseGraph: no edge");
            return *foundEdgeWeight;
        }

        void removeEdge(std::size_t fromVertexId,
            std::size_t toVertexId) override {
            edgeWeightTree_.erase({ fromVertexId, toVertexId });
            if (!isDirected_)
                edgeWeightTree_.erase({ toVertexId, fromVertexId });
        }

        void forEachNeighbor(
            std::size_t vertexId,
            const std::function<void(std::size_t, const EdgeWeight&)>& neighborCallback
        ) const override {
            edgeWeightTree_.rangeForEach(
                { vertexId, 0 },
                { vertexId, std::numeric_limits<std::size_t>::max() },
                [&neighborCallback, vertexId](const EdgeKey& edgeKey,
                    const EdgeWeight& edgeWeight) {
                        if (edgeKey.fromVertexId == vertexId)
                            neighborCallback(edgeKey.toVertexId, edgeWeight);
                });
        }

        void forEachVertex(
            const std::function<void(std::size_t)>& vertexCallback
        ) const override {
            vertexDataTree_.forEach(
                [&vertexCallback](std::size_t vertexId, const VertexData&) {
                    vertexCallback(vertexId);
                });
        }

        void forEachEdge(
            const std::function<void(std::size_t, std::size_t, const EdgeWeight&)>& edgeCallback
        ) const override {
            edgeWeightTree_.forEach(
                [&](const EdgeKey& edgeKey, const EdgeWeight& edgeWeight) {
                    if (isDirected_ || edgeKey.fromVertexId < edgeKey.toVertexId)
                        edgeCallback(edgeKey.fromVertexId,
                            edgeKey.toVertexId,
                            edgeWeight);
                });
        }

        std::size_t vertexCount() const override {
            return vertexDataTree_.size();
        }

        std::size_t edgeCount() const override {
            return isDirected_
                ? edgeWeightTree_.size()
                : edgeWeightTree_.size() / 2;
        }

        bool isDirected() const override { return isDirected_; }
    };

} // namespace lab3