#pragma once

#include "Sequence.h" //ArraySequence<T>, Maybe<T>, базовый Sequence<T>
#include "AvlTree.h" //AvlTree<K, V>

#include <cstddef> //std::size_t
#include <functional> //std::function
#include <limits> //std::numeric_limits<std::size_t>::max()
#include <stdexcept> //std::out_of_range, std::invalid_argument

namespace lab3 {

    // ================= IGraph =================
    template<typename Data, typename Weight>
    class IGraph {
    public:
        virtual ~IGraph() = default; //деструктор

        virtual std::size_t addVertex(const Data& d) = 0; //добавить вершину с данными d, возвращает id новой вершины
        virtual bool hasVertex(std::size_t id) const = 0; //есть ли вершина с таким id
        virtual const Data& getVertexData(std::size_t id) const = 0; //получить данные вершины
        virtual void removeVertex(std::size_t id) = 0; //удалить вершину, при удалении вершины все инцидентные ребра тоже удаляются

        virtual void addEdge(std::size_t from, std::size_t to, const Weight& w) = 0; //добавить ребро from -> to с весом w
        virtual bool hasEdge(std::size_t from, std::size_t to) const = 0; //есть ли ребро
        virtual Weight getEdgeWeight(std::size_t from, std::size_t to) const = 0; //получить вес
        virtual void removeEdge(std::size_t from, std::size_t to) = 0; //удалить ребро
        //вызвать f(neighbor_id, weight) для каждого соседа вершины v
        virtual void forEachNeighbor(std::size_t v, const std::function<void(std::size_t, const Weight&)>& f) const = 0;
        //вызвать f(id) для каждой существующей вершины
        virtual void forEachVertex(const std::function<void(std::size_t)>& f) const = 0;
        //вызвать f(from, to, weight) для каждого ребра
        virtual void forEachEdge(const std::function<void(std::size_t, std::size_t, const Weight&)>& f) const = 0;

        virtual std::size_t vertexCount() const = 0; //количество вершин
        virtual std::size_t edgeCount() const = 0; //количество ребер
        virtual bool isDirected() const = 0; //направленность
    };

    // ================= DenseGraph =================
    //плотная матрица смежности
    template<typename Data, typename Weight>
    class DenseGraph : public IGraph<Data, Weight> {
        lab2::ArraySequence<Data> vertices_; //данные вершин (индекс в ArraySequence совпадает с id вершины)
        lab2::ArraySequence<lab2::Maybe<Weight>> matrix_; //плоская матрица смежности. Размер n_ * n_. Ячейка [i * n_ + j] соответствует ребру i -> j
        lab2::ArraySequence<bool> alive_; //флаги «вершина жива»
        std::size_t n_ = 0; //размер матрицы
        std::size_t aliveCount_ = 0; //число живых вершин
        bool directed_; //направленный ли граф
         
        std::size_t idx(std::size_t from, std::size_t to) const { //превращает пару (from, to) в индекс плоского массива (from * n_ + to)
            return from * n_ + to;
        }

    public:
        //explicit — запрет неявного преобразования bool в DenseGraph
        explicit DenseGraph(bool directed) : directed_(directed) {}

        std::size_t addVertex(const Data& d) override { //добавление вершины
            std::size_t newN = n_ + 1;
            lab2::ArraySequence<lab2::Maybe<Weight>> newM;
            newM.Reserve(newN * newN);
            for (std::size_t i = 0; i < newN * newN; ++i) newM.Append({}); //Append({}) — Maybe<Weight>{}, то есть {false, Weight{}}
            //копируем старую матрицу в новую
            for (std::size_t i = 0; i < n_; ++i)
                for (std::size_t j = 0; j < n_; ++j)
                    newM.Get(i * newN + j) = matrix_.Get(i * n_ + j);
            matrix_ = std::move(newM); //переносим владение массивом из newM в matrix_
            vertices_.Append(d);
            alive_.Append(true);
            ++aliveCount_;
            return n_++; //возвращаем старое значение n_ (это id новой вершины — он равен n_ до инкремента), потом увеличиваем n_
        }

        bool hasVertex(std::size_t id) const override { //есть ли вершина
            return id < n_ && alive_.Get(id);
        }
        const Data& getVertexData(std::size_t id) const override { //получить данные из вершины
            if (!hasVertex(id)) throw std::out_of_range("DenseGraph: no vertex");
            return vertices_.Get(id);
        }
        void removeVertex(std::size_t id) override { //удалить вершину
            if (!hasVertex(id)) return;
            alive_.Get(id) = false;
            --aliveCount_;
            //удаляем все ребра, инцидентные вершине
            for (std::size_t i = 0; i < n_; ++i) {
                matrix_.Get(idx(id, i)).has = false;
                matrix_.Get(idx(i, id)).has = false;
            }
        }

        void addEdge(std::size_t from, std::size_t to, const Weight& w) override { //добавить ребро
            if (!hasVertex(from) || !hasVertex(to))
                throw std::invalid_argument("DenseGraph: vertex missing");
            matrix_.Get(idx(from, to)) = { true, w };
            if (!directed_) matrix_.Get(idx(to, from)) = { true, w }; //гарантирует симметрию матрицы
        }
        bool hasEdge(std::size_t from, std::size_t to) const override { //есть ли ребро
            if (!hasVertex(from) || !hasVertex(to)) return false;
            return matrix_.Get(idx(from, to)).has;
        }
        Weight getEdgeWeight(std::size_t from, std::size_t to) const override { //получить вес ребра
            if (!hasEdge(from, to)) throw std::out_of_range("DenseGraph: no edge");
            return matrix_.Get(idx(from, to)).value;
        }
        void removeEdge(std::size_t from, std::size_t to) override { //удалить ребро
            if (!hasVertex(from) || !hasVertex(to)) return;
            matrix_.Get(idx(from, to)).has = false;
            if (!directed_) matrix_.Get(idx(to, from)).has = false;
        }
        //для каждого соседа вершины
        void forEachNeighbor(std::size_t v, const std::function<void(std::size_t, const Weight&)>& f) const override {
            for (std::size_t u = 0; u < n_; ++u) {
                if (!alive_.Get(u)) continue;
                const auto& c = matrix_.Get(idx(v, u));
                if (c.has) f(u, c.value); //c.has — есть ли ребро v -> u
            }
        }
        //для каждой вершины
        void forEachVertex(const std::function<void(std::size_t)>& f) const override {
            for (std::size_t i = 0; i < n_; ++i) if (alive_.Get(i)) f(i);
        }
        //для каждого ребра
        void forEachEdge(const std::function<void(std::size_t, std::size_t, const Weight&)>& f) const override {
            for (std::size_t i = 0; i < n_; ++i) {
                if (!alive_.Get(i)) continue;
                for (std::size_t j = 0; j < n_; ++j) {
                    if (!alive_.Get(j)) continue;
                    if (!directed_ && i >= j) continue;
                    const auto& c = matrix_.Get(idx(i, j));
                    if (c.has) f(i, j, c.value);
                }
            }
        }

        std::size_t vertexCount() const override { return aliveCount_; } //количество вершин
        std::size_t edgeCount() const override { //количество ребер
            std::size_t cnt = 0;
            for (std::size_t i = 0; i < n_; ++i) {
                if (!alive_.Get(i)) continue;
                for (std::size_t j = 0; j < n_; ++j) {
                    if (!alive_.Get(j)) continue;
                    if (!directed_ && i >= j) continue;
                    if (matrix_.Get(idx(i, j)).has) ++cnt;
                }
            }
            return cnt;
        }
        bool isDirected() const override { return directed_; } //ориентированный или нет
    };

    // ================= SparseGraph =================
    //AvlTree требует operator< для ключа
    struct EdgeKey {
        std::size_t from = 0;
        std::size_t to = 0;
        bool operator<(const EdgeKey& o) const {
            return from != o.from ? from < o.from : to < o.to; //если from различаются, сравниваем from; иначе сравниваем to
        }
    };
    //реализация через разреженную матрицу на AVL-дереве
    template<typename Data, typename Weight>
    class SparseGraph : public IGraph<Data, Weight> {
        lab2::AvlTree<std::size_t, Data> vertices_; //вершины. Ключ — id, значение — Data
        lab2::AvlTree<EdgeKey, Weight> edges_; //ребра. Ключ — EdgeKey{from, to}, значение — Weight
        std::size_t nextId_ = 0; //счетчик для выдачи id новым вершинам
        bool directed_; //направленность

    public:
        explicit SparseGraph(bool directed) : directed_(directed) {}

        std::size_t addVertex(const Data& d) override { //добавить вершину
            std::size_t id = nextId_++;
            vertices_.insert(id, d);
            return id;
        }
        bool hasVertex(std::size_t id) const override { //есть ли вершина
            return vertices_.contains(id);
        }
        const Data& getVertexData(std::size_t id) const override { //получить данные из вершины
            const Data* p = vertices_.find(id);
            if (!p) throw std::out_of_range("SparseGraph: no vertex");
            return *p;
        }
        static bool isIncident(const EdgeKey& e, std::size_t id) { //является ли ребро инцидентным вершине
            return e.from == id || e.to == id;
        }
        void removeVertex(std::size_t id) override { //удалить вершину
            if (!hasVertex(id)) return;
            vertices_.erase(id);
            //проходим по всем рёбрам и собираем те, которые инцидентны вершине id (from == id или to == id), складываем в toRemove
            lab2::ArraySequence<EdgeKey> toRemove;
            edges_.forEach([&toRemove, id](const EdgeKey& e, const Weight&) {
                if (isIncident(e, id)) {
                    toRemove.Append(e);
                }
            });
            for (std::size_t i = 0; i < toRemove.Length(); ++i)
                edges_.erase(toRemove.Get(i));
        }

        void addEdge(std::size_t from, std::size_t to, const Weight& w) override { //добавить ребро
            if (!hasVertex(from) || !hasVertex(to)) throw std::invalid_argument("SparseGraph: vertex missing");
            edges_.insert({ from, to }, w);
            if (!directed_) edges_.insert({ to, from }, w);
        }
        bool hasEdge(std::size_t from, std::size_t to) const override { //есть ли ребро
            if (!hasVertex(from) || !hasVertex(to)) return false;
            return edges_.contains({ from, to });
        }
        Weight getEdgeWeight(std::size_t from, std::size_t to) const override { //получить вес ребра
            const Weight* p = edges_.find({ from, to });
            if (!p) throw std::out_of_range("SparseGraph: no edge");
            return *p;
        }
        void removeEdge(std::size_t from, std::size_t to) override { //удалить ребро
            edges_.erase({ from, to });
            if (!directed_) edges_.erase({ to, from });
        }
        //применить функцию ко всем соседям
        void forEachNeighbor(std::size_t v, const std::function<void(std::size_t, const Weight&)>& f) const override {
            edges_.rangeForEach(
                { v, 0 },
                { v, std::numeric_limits<std::size_t>::max() }, //std::numeric_limits<std::size_t>::max() — верхняя граница, любой реальный to меньше
                [&f, v](const EdgeKey& k, const Weight& w) {
                    if (k.from == v) f(k.to, w);
                });
        }
        //для каждой вершины
        void forEachVertex(const std::function<void(std::size_t)>& f) const override {
            vertices_.forEach([&f](std::size_t id, const Data&) { f(id); }); //по возрастанию id
        }
        //для каждого ребра
        void forEachEdge(const std::function<void(std::size_t, std::size_t, const Weight&)>& f) const override {
            edges_.forEach([&](const EdgeKey& k, const Weight& w) {
                if (directed_ || k.from < k.to) f(k.from, k.to, w); //для неориентированного
                });
        }

        std::size_t vertexCount() const override { return vertices_.size(); } //количество вершин
        std::size_t edgeCount() const override { //количество ребер
            return directed_ ? edges_.size() : edges_.size() / 2;
        }
        bool isDirected() const override { return directed_; } //ориентированный ли
    };

} // namespace lab3