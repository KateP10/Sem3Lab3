#pragma once

#include "Graph.h"

#include <random>    //std::mt19937, std::uniform_real_distribution, std::uniform_int_distribution
#include <stdexcept> //std::invalid_argument

namespace lab3 {

    //случайный граф: вероятность ребра edgeProbability, вес 1...maximumWeight
    //GraphType — это класс-шаблон с двумя параметрами типа
    template<template<typename, typename> class GraphType, typename VertexData, typename EdgeWeight>
    //vertexCount — число вершин, edgeProbability — вероятность ребра, от 0 до 1, maximumWeight — максимальный вес ребра
    //isDirected — направленный ли граф, randomSeed — seed для RNG
    GraphType<VertexData, EdgeWeight>* generateRandomGraph(
        std::size_t vertexCount,
        double edgeProbability,
        EdgeWeight maximumWeight,
        bool isDirected,
        unsigned randomSeed) {

        if (edgeProbability < 0.0 || edgeProbability > 1.0) //некорректная вероятность
            throw std::invalid_argument("Generator: edgeProb out of [0,1]");

        //создание графа
        auto* graph = new GraphType<VertexData, EdgeWeight>(isDirected);
        for (std::size_t vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex)
            graph->addVertex(static_cast<VertexData>(vertexIndex)); //static_cast<VertexData>(vertexIndex) — приводим size_t к типу VertexData

        std::mt19937 randomGenerator(randomSeed); //mt19937 — Mersenne Twister, стандартный PRNG
        //распределение, возвращающее число из [0, 1). Используем для решения: добавлять ребро или нет
        std::uniform_real_distribution<double> probabilityDistribution(0.0, 1.0);
        //распределение целых от 1 до maximumWeight включительно
        std::uniform_int_distribution<int> weightDistribution(1, static_cast<int>(maximumWeight));

        //генерация ребер
        for (std::size_t fromVertexIndex = 0; fromVertexIndex < vertexCount; ++fromVertexIndex) {
            for (std::size_t toVertexIndex = 0; toVertexIndex < vertexCount; ++toVertexIndex) {
                if (fromVertexIndex == toVertexIndex) continue; //петли
                if (!isDirected && fromVertexIndex > toVertexIndex) continue; //неориентированный
                if (probabilityDistribution(randomGenerator) < edgeProbability)
                    graph->addEdge(fromVertexIndex, toVertexIndex,
                        static_cast<EdgeWeight>(weightDistribution(randomGenerator)));
            }
        }
        return graph;
    }

    //связный неориентированный граф (дерево + доп.ребра)
    template<template<typename, typename> class GraphType, typename VertexData, typename EdgeWeight>
    GraphType<VertexData, EdgeWeight>* generateConnectedGraph(
        std::size_t vertexCount,
        unsigned randomSeed) {

        auto* graph = new GraphType<VertexData, EdgeWeight>(false);
        for (std::size_t vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex)
            graph->addVertex(static_cast<VertexData>(vertexIndex));

        std::mt19937 randomGenerator(randomSeed);
        std::uniform_int_distribution<int> weightDistribution(1, 100); // веса в [1, 100]

        for (std::size_t vertexIndex = 1; vertexIndex < vertexCount; ++vertexIndex) {
            //для каждой вершины vertexIndex выбирается одна вершина parentVertexIndex из [0, vertexIndex−1] (уже обработанных), и добавляется ребро parentVertexIndex -> vertexIndex
            std::size_t parentVertexIndex = static_cast<std::size_t>(randomGenerator()) % vertexIndex;
            graph->addEdge(parentVertexIndex, vertexIndex,
                static_cast<EdgeWeight>(weightDistribution(randomGenerator)));
        }
        //доп.ребра
        std::size_t extraEdgeCount = vertexCount / 4; //примерно четверть доп.ребер
        //выбираем случайные вершины
        std::uniform_int_distribution<std::size_t> vertexDistribution(0, vertexCount - 1);
        for (std::size_t extraEdgeIndex = 0; extraEdgeIndex < extraEdgeCount; ++extraEdgeIndex) {
            std::size_t firstVertexIndex = vertexDistribution(randomGenerator);
            std::size_t secondVertexIndex = vertexDistribution(randomGenerator);
            if (firstVertexIndex != secondVertexIndex)
                graph->addEdge(firstVertexIndex, secondVertexIndex,
                    static_cast<EdgeWeight>(weightDistribution(randomGenerator)));
        }
        return graph;
    }

    //DAG с ребрами только «вперёд» (fromVertexIndex -> toVertexIndex при toVertexIndex > fromVertexIndex)
    template<template<typename, typename> class GraphType, typename VertexData, typename EdgeWeight>
    GraphType<VertexData, EdgeWeight>* generateDirectedAcyclicGraph(
        std::size_t vertexCount,
        unsigned randomSeed) {

        auto* graph = new GraphType<VertexData, EdgeWeight>(true); //по определению направленный
        for (std::size_t vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex)
            graph->addVertex(static_cast<VertexData>(vertexIndex));

        std::mt19937 randomGenerator(randomSeed);
        //для решения «добавлять ребро или нет»
        std::uniform_real_distribution<double> probabilityDistribution(0.0, 1.0);
        std::uniform_int_distribution<int> weightDistribution(1, 100); //вес

        //генерация ребер
        //внутренний цикл идёт от toVertexIndex = fromVertexIndex + 1, а не от 0,
        //значит, рассматриваются только ребра вида fromVertexIndex -> toVertexIndex с toVertexIndex > fromVertexIndex
        for (std::size_t fromVertexIndex = 0; fromVertexIndex < vertexCount; ++fromVertexIndex) {
            for (std::size_t toVertexIndex = fromVertexIndex + 1; toVertexIndex < vertexCount; ++toVertexIndex) {
                if (probabilityDistribution(randomGenerator) < 0.3)
                    graph->addEdge(fromVertexIndex, toVertexIndex,
                        static_cast<EdgeWeight>(weightDistribution(randomGenerator)));
            }
        }
        return graph;
    }

} // namespace lab3