#pragma once

#include "Graph.h" //IGraph, EdgeKey, DenseGraph, SparseGraph
#include "PriorityQueue.h"
#include "Sequence.h" //ArraySequence, Maybe

#include <algorithm> //std::sort и std::swap
#include <limits> //td::numeric_limits<Weight>::max() — бесконечность
#include <stdexcept> //std::invalid_argument, std::runtime_error
#include <utility> //std::move

namespace lab3 {

    // ================= DSU =================
    //DSU — система непересекающихся множеств
    //parent_ — для каждой вершины хранит ее «родителя» в дереве. Корень множества — тот, у кого parent_[x] == x
    //rank_ — ранг множества (приблизительная высота дерева). Используется для объединения по рангу — чтобы дерево не вырождалось
    class DSU {
        lab2::ArraySequence<int> parent_, rank_;
    public:
        //explicit — запрет неявного преобразования size_t -> DSU
        explicit DSU(std::size_t n) {
            for (std::size_t i = 0; i < n; ++i) {
                //parent_[i] = i — вершина сама себе корень. Все множества изначально одиночные — каждая вершина в своем множестве
                parent_.Append(static_cast<int>(i));
                rank_.Append(0); //дерево из одного узла
            }
        }
        int find(int x) { //найти корень множества, содержащего x
            while (parent_.Get(x) != x) {
                parent_.Get(x) = parent_.Get(parent_.Get(x)); //прыгаем через одного, то есть идем не к родителю, а к дедушке
                x = parent_.Get(x);
            }
            return x;
        }
        bool unite(int a, int b) { //объединить два множества
            a = find(a); b = find(b); //найти корни обоих множеств
            if (a == b) return false;
            if (rank_.Get(a) < rank_.Get(b)) std::swap(a, b); //хотим, чтобы a был корнем большего (или равного) множества, а b — меньшего
            parent_.Get(b) = a; //прикрепляем корень b к корню a
            if (rank_.Get(a) == rank_.Get(b)) rank_.Get(a)++;
            return true;
        }
    };

    // ================= кратчайшие маршруты =================
    template<typename Weight>
    struct ShortestPaths {
        lab2::ArraySequence<Weight> dist; //кратчайшее расстояние от источника до v
        lab2::ArraySequence<std::size_t> prev; //вершина, из которой пришли в v в кратчайшем пути
        lab2::ArraySequence<bool> hasPrev; //был ли обновлён prev[v]. Нужно, потому что prev[v] = 0 может означать и «пришли из 0», и «не обновляли»
        bool hasNegativeCycle = false; //true, если обнаружен отрицательный цикл
    };

    namespace detail { //вспомогательные функции

        template<typename Data, typename Weight>
        std::size_t maxVertexId(const IGraph<Data, Weight>& g) { //найти максимальный id среди всех вершин графа
            std::size_t maxId = 0;
            bool any = false; //флаг «есть ли хоть одна вершина»
            g.forEachVertex([&](std::size_t id) {
                if (!any || id > maxId) { maxId = id; any = true; }
                });
            return any ? maxId : 0;
        }

        template<typename Weight>
        Weight infWeight() { //вернуть «бесконечность» для данного типа Weight (в алгоритмах мы инициализируем dist значением INF — «неизвестное расстояние»)
            return std::numeric_limits<Weight>::max();
        }

    } // namespace detail

    // ================= Дейкстра =================
    template<typename Data, typename Weight>
    ShortestPaths<Weight> dijkstra(const IGraph<Data, Weight>& g, std::size_t source) {
        if (!g.hasVertex(source)) //проверка источника
            throw std::invalid_argument("Dijkstra: source missing");

        std::size_t S = detail::maxVertexId(g) + 1; //размер массивов (максимальный id + 1)
        Weight INF = detail::infWeight<Weight>(); //«бесконечность» для типа Weight

        ShortestPaths<Weight> res;
        for (std::size_t i = 0; i < S; ++i) {
            res.dist.Append(INF); //массив расстояний, инициализирован INF
            res.prev.Append(0); //массив предков, инициализирован 0
            res.hasPrev.Append(false); //массив флагов, инициализирован false
        }
        res.dist.Set(source, Weight{}); //расстояние до источника = 0

        lab2::PriorityQueue<std::size_t, Weight> pq; //хранит id вершины и ее текущее расстояние
        pq.Enqueue(source, Weight{}); //кладем источник с приоритетом 0

        while (!pq.Empty()) { //пустая очередь = все достижимые вершины обработаны
            std::size_t u = pq.Dequeue(); //извлечь вершину с минимальным расстоянием
            g.forEachNeighbor(u, [&](std::size_t v, const Weight& w) {
                Weight du = res.dist.Get(u); //текущее расстояние до u
                if (du == INF) return;
                Weight nd = du + w; //новое расстояние через u: dist[u] + weight(u, v)
                if (nd < res.dist.Get(v)) { //если новое расстояние меньше текущего — нужно обновить
                    res.dist.Set(v, nd); //обновить расстояние
                    res.prev.Set(v, u); //запомнить, что пришли из u
                    res.hasPrev.Set(v, true); //флаг
                    pq.Enqueue(v, nd); //добавить v в очередь с новым приоритетом
                }
                });
        }
        return res;
    }

    // ================= Беллман-Форд =================
    template<typename Data, typename Weight>
    ShortestPaths<Weight> bellmanFord(const IGraph<Data, Weight>& g, std::size_t source) {
        //проверка источника и инициализация
        if (!g.hasVertex(source))
            throw std::invalid_argument("BellmanFord: source missing");

        std::size_t S = detail::maxVertexId(g) + 1;
        Weight INF = detail::infWeight<Weight>();

        ShortestPaths<Weight> res;
        for (std::size_t i = 0; i < S; ++i) {
            res.dist.Append(INF);
            res.prev.Append(0);
            res.hasPrev.Append(false);
        }
        res.dist.Set(source, Weight{});
        //идея: собрать все ребра в плоский массив. Для неориентированного графа — оба направления для каждого ребра
        struct E { std::size_t u, v; Weight w; };
        lab2::ArraySequence<E> edges;
        g.forEachEdge([&](std::size_t u, std::size_t v, const Weight& w) {
            edges.Append({ u, v, w });
            if (!g.isDirected()) edges.Append({ v, u, w });
            });

        std::size_t V = g.vertexCount();
        //кратчайший путь в графе без отрицательных циклов простой (не содержит повторяющихся вершин), значит, не более V − 1 ребер
        for (std::size_t it = 0; it + 1 < V; ++it) {
            bool changed = false; //флаг «было ли хоть одно обновление на этом проходе»
            for (std::size_t i = 0; i < edges.Length(); ++i) {
                const E& e = edges.Get(i);
                Weight du = res.dist.Get(e.u); //расстояние до u
                if (du == INF) continue;
                Weight nd = du + e.w; //новое расстояние через u
                if (nd < res.dist.Get(e.v)) { //если меньше текущего — обновить
                    res.dist.Set(e.v, nd); //обновить dist[v]
                    res.prev.Set(e.v, e.u); //запомнить предка
                    res.hasPrev.Set(e.v, true); //флаг
                    changed = true;
                }
            }
            if (!changed) break; //досрочный выход. Если на всем проходе ничего не обновилось — значит, все расстояния окончательные, дальше проходить не нужно
        }
        //проверка на отрицательный цикл
        //еще один проход по рёбрам — после V − 1 основных. Если на нем что-то обновляется — значит, есть отрицательный цикл
        for (std::size_t i = 0; i < edges.Length(); ++i) {
            const E& e = edges.Get(i);
            Weight du = res.dist.Get(e.u);
            if (du == INF) continue;
            if (du + e.w < res.dist.Get(e.v)) {
                res.hasNegativeCycle = true;
                break;
            }
        }
        return res;
    }

    // ================= Прима и Крускала =================
    template<typename Weight>
    struct MSTResult {
        lab2::ArraySequence<EdgeKey> edges; //список ребер остова
        Weight totalCost{}; //суммарная стоимость
        bool exists = true; //существует ли остов
    };

    // ================= Прим =================
    template<typename Data, typename Weight>
    MSTResult<Weight> prim(const IGraph<Data, Weight>& g) {
        if (g.isDirected()) //проверка направленности (Прим работает только на неориентированных графах)
            throw std::invalid_argument("Prim: needs undirected graph");

        MSTResult<Weight> res;
        if (g.vertexCount() == 0) return res; //обработка пустого графа
        //выбор стартовой вершины
        std::size_t start = 0;
        bool found = false;
        g.forEachVertex([&](std::size_t id) {
            if (!found) { start = id; found = true; } //берем первую
            });
        if (!found) return res;
        //инициализация массивов
        std::size_t S = detail::maxVertexId(g) + 1;
        Weight INF = detail::infWeight<Weight>();

        lab2::ArraySequence<Weight> key; //key[v] — вес лучшего известного ребра, соединяющего v с уже построенным деревом
        lab2::ArraySequence<std::size_t> parent; //parent[v] — через какую вершину это ребро
        lab2::ArraySequence<bool> inMST; //inMST[v] — включена ли v в дерево
        for (std::size_t i = 0; i < S; ++i) {
            key.Append(INF);
            parent.Append(0);
            inMST.Append(false);
        }
        key.Set(start, Weight{}); //стартовая вершина уже в дереве с весом 0

        lab2::PriorityQueue<std::size_t, Weight> pq; //очередь вершин по ключу (весу ребра в дерево)
        pq.Enqueue(start, Weight{});

        while (!pq.Empty()) {
            std::size_t u = pq.Dequeue(); //извлечь вершину с минимальным ключом. Это вершина, которая ближе всех к дереву
            if (inMST.Get(u)) continue; //защита от повторного извлечения
            inMST.Set(u, true); //включаем u в дерево

            g.forEachNeighbor(u, [&](std::size_t v, const Weight& w) { //если v еще не в дереве и вес ребра (u, v) меньше текущего ключа v — обновляем
                if (!inMST.Get(v) && w < key.Get(v)) {
                    key.Set(v, w); //новое лучшее ребро для v
                    parent.Set(v, u);
                    pq.Enqueue(v, w); //добавить v в очередь с новым приоритетом
                }
                });
        }
        //проверка связности
        bool allVisited = true;
        g.forEachVertex([&](std::size_t v) {
            if (!inMST.Get(v)) allVisited = false;
            });
        if (!allVisited) { res.exists = false; return res; }
        //сборка результата
        g.forEachVertex([&](std::size_t v) {
            if (v == start) return;
            std::size_t p = parent.Get(v); //через какую вершину пришли в v
            res.edges.Append({ p, v }); //добавляем ребро (p, v) в результат
            res.totalCost = res.totalCost + key.Get(v); //суммируем стоимость
            });
        return res;
    }

    // ================= Крускал =================
    template<typename Data, typename Weight>
    MSTResult<Weight> kruskal(const IGraph<Data, Weight>& g) {
        if (g.isDirected()) throw std::invalid_argument("Kruskal: needs undirected graph"); //Крускал — только для неориентированных
        //сбор ребер
        MSTResult<Weight> res;

        struct E { Weight w; EdgeKey key; }; //структура для ребра: вес + ключ (откуда, куда)
        std::size_t Ecount = 0; //счетчик ребер
        g.forEachEdge([&Ecount](std::size_t, std::size_t, const Weight&) { ++Ecount; }); //считаем число ребер
        E* arr = new E[Ecount];
        std::size_t idx = 0;
        g.forEachEdge([&](std::size_t u, std::size_t v, const Weight& w) { //заполняем массив
            arr[idx++] = { w, { u, v } };
            });
        std::sort(arr, arr + Ecount, [](const E& a, const E& b) { return a.w < b.w; }); //сортируем ребра по весу (по возрастанию)

        DSU dsu(g.vertexCount()); //создаем DSU на число вершин. У каждой вершины — свое множество
        res.totalCost = Weight{}; //обнуляем стоимость

        for (std::size_t i = 0; i < Ecount; ++i) {
            if (dsu.unite(static_cast<int>(arr[i].key.from),  static_cast<int>(arr[i].key.to))) { //пытаемся объединить множества концов ребра
                res.edges.Append(arr[i].key); //добавляем ребро в остов
                res.totalCost = res.totalCost + arr[i].w; //суммируем стоимость
            }
        }
        delete[] arr;
        //проверка связности
        //условие «остов существует»: в остове V − 1 ребер (дерево на V вершинах). Если получилось меньше — граф несвязный
        if (res.edges.Length() + 1 != g.vertexCount() && g.vertexCount() > 0)
            res.exists = false;
        return res;
    }

    // ================= компоненты связности =================
    //возвращает ArraySequence компонент, каждая компонента — ArraySequence<size_t>
    template<typename Data, typename Weight>
    lab2::ArraySequence<lab2::ArraySequence<std::size_t>>
        connectedComponents(const IGraph<Data, Weight>& g) {
        if (g.isDirected()) throw std::invalid_argument("Components: needs undirected graph"); //компоненты — для неориентированных

        lab2::ArraySequence<lab2::ArraySequence<std::size_t>> result; //пустой список компонент
        std::size_t S = detail::maxVertexId(g) + 1; //размер массива visited
        lab2::ArraySequence<bool> visited; //флаги «посещена ли вершина»
        for (std::size_t i = 0; i < S; ++i) visited.Append(false);

        g.forEachVertex([&](std::size_t start) { //обходим все вершины. Для каждой не посещенной start
            if (visited.Get(start)) return; //если уже посещена — пропустить (она уже в какой-то компоненте)
            lab2::ArraySequence<std::size_t> comp; //новая компонента
            lab2::ArraySequence<std::size_t> queue; //BFS-очередь
            queue.Append(start);
            visited.Set(start, true);
            for (std::size_t qh = 0; qh < queue.Length(); ++qh) { //qh — индекс «головы» очереди
                std::size_t u = queue.Get(qh);
                comp.Append(u);
                g.forEachNeighbor(u, [&](std::size_t v, const Weight&) {
                    if (!visited.Get(v)) {
                        visited.Set(v, true);
                        queue.Append(v); //добавляем в очередь для дальнейшего обхода
                    }
                    });
            }
            result.Append(std::move(comp)); //добавляем компоненту в результат
            });
        return result; //обходим все вершины, достижимые из start. Все они — одна компонента
    }

    // =================топологически упорядочить DAG =================
    template<typename Data, typename Weight>
    lab2::ArraySequence<std::size_t>
        topologicalSort(const IGraph<Data, Weight>& g) {
        if (!g.isDirected()) throw std::invalid_argument("TopoSort: needs directed graph"); //только для направленных
        //входящая степень вершины v — число ребер, входящих в v
        //подсчет входящих степеней
        std::size_t S = detail::maxVertexId(g) + 1;
        lab2::ArraySequence<int> indeg;
        for (std::size_t i = 0; i < S; ++i) indeg.Append(0);
        g.forEachEdge([&](std::size_t, std::size_t v, const Weight&) {
            indeg.Get(v)++;
            });
        //вершины с нулевой входящей степенью не имеют предков. Их можно сразу поставить в начало порядка
        lab2::ArraySequence<std::size_t> queue;
        g.forEachVertex([&](std::size_t id) {
            if (indeg.Get(id) == 0) queue.Append(id);
            });

        lab2::ArraySequence<std::size_t> result;
        for (std::size_t qh = 0; qh < queue.Length(); ++qh) { //BFS-очередь. qh — голова
            std::size_t u = queue.Get(qh);
            result.Append(u);
            g.forEachNeighbor(u, [&](std::size_t v, const Weight&) {
                --indeg.Get(v); //уменьшаем входящую степень v. Мы убрали предка u — теперь у v меньше зависимостей
                if (indeg.Get(v) == 0) queue.Append(v); //если все предки обработаны (степень стала 0) — v готова к обработке. Кладем в очередь
                });
        }
        //проверка на цикл
        if (result.Length() != g.vertexCount()) throw std::runtime_error("TopoSort: cycle detected");
        return result;
    }

} // namespace lab3