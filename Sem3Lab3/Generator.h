#pragma once

#include "Graph.h"

#include <random> //std::mt19937, std::uniform_real_distribution, std::uniform_int_distribution
#include <stdexcept> //std::invalid_argument

namespace lab3 {

    //случайный граф: вероятность ребра p, вес 1...maxWeight
    //GraphT — это класс-шаблон с двумя параметрами типа
    template<template<typename, typename> class GraphT, typename Data, typename Weight>
    //std::size_t n — число вершин, double edgeProb — вероятность ребра, от 0 до 1, Weight maxWeight — максимальный вес ребра
    //bool directed — направленный ли граф, unsigned seed — seed для RNG
    GraphT<Data, Weight>* generateRandom(std::size_t n, double edgeProb, Weight maxWeight,bool directed, unsigned seed) {
        if (edgeProb < 0.0 || edgeProb > 1.0) //некорректная вероятность
            throw std::invalid_argument("Generator: edgeProb out of [0,1]");
        //создание графа
        auto* g = new GraphT<Data, Weight>(directed);
        for (std::size_t i = 0; i < n; ++i) g->addVertex(static_cast<Data>(i)); //static_cast<Data>(i) — приводим size_t к типу Data

        std::mt19937 rng(seed); //mt19937 — Mersenne Twister, стандартный PRNG
        //распределение, возвращающее число из [0, 1). Используем для решения: добавлять ребро или нет
        std::uniform_real_distribution<double> prob(0.0, 1.0);
        std::uniform_int_distribution<int> wdist(1, static_cast<int>(maxWeight)); //распределение целых от 1 до maxWeight включительно
        //генерация ребер
        for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t j = 0; j < n; ++j) {
                if (i == j) continue; //петли
                if (!directed && i > j) continue; //неориентированный
                if (prob(rng) < edgeProb)
                    g->addEdge(i, j, static_cast<Weight>(wdist(rng)));
            }
        }
        return g;
    }

    //связный неориентированный граф (дерево + доп.ребра)
    template<template<typename, typename> class GraphT, typename Data, typename Weight>
    GraphT<Data, Weight>* generateConnected(std::size_t n, unsigned seed) {
        auto* g = new GraphT<Data, Weight>(false);
        for (std::size_t i = 0; i < n; ++i) g->addVertex(static_cast<Data>(i));

        std::mt19937 rng(seed);
        std::uniform_int_distribution<int> wdist(1, 100); // веса в [1, 100]

        for (std::size_t i = 1; i < n; ++i) {
            //для каждой вершины i выбирается одна вершина p из [0, i−1] (уже обработанных), и добавляется ребро p -> i
            std::size_t p = static_cast<std::size_t>(rng()) % i;
            g->addEdge(p, i, static_cast<Weight>(wdist(rng)));
        }
        //доп.ребра
        std::size_t extra = n / 4; //примерно четверть доп.ребер
        std::uniform_int_distribution<std::size_t> vdist(0, n - 1); //выбираем случайные вершины
        for (std::size_t k = 0; k < extra; ++k) {
            std::size_t u = vdist(rng), v = vdist(rng);
            if (u != v) g->addEdge(u, v, static_cast<Weight>(wdist(rng)));
        }
        return g;
    }

    //DAG с ребрами только «вперёд» (i -> j при j > i)
    template<template<typename, typename> class GraphT, typename Data, typename Weight>
    GraphT<Data, Weight>* generateDAG(std::size_t n, unsigned seed) {
        auto* g = new GraphT<Data, Weight>(true); //по определению направленный
        for (std::size_t i = 0; i < n; ++i) g->addVertex(static_cast<Data>(i));

        std::mt19937 rng(seed);
        std::uniform_real_distribution<double> prob(0.0, 1.0); //для решения «добавлять ребро или нет»
        std::uniform_int_distribution<int> wdist(1, 100); //вес
        //генерация ребер
        //внутренний цикл идёт от j = i + 1, а не от 0, значит, рассматриваются только ребра вида i -> j с j > i
        for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t j = i + 1; j < n; ++j) {
                if (prob(rng) < 0.3)
                    g->addEdge(i, j, static_cast<Weight>(wdist(rng)));
            }
        }
        return g;
    }

} // namespace lab3