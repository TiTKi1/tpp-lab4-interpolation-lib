#pragma once

#include "WeightedGraph.h"

#include <cstddef>
#include <limits>
#include <vector>

// Алгоритми пошуку найкоротших шляхів (бібліотека лабораторної роботи №4,
// варіант 10), доповнені перевірками та генеруванням винятків.

// Позначка "попередника немає" у дереві найкоротших шляхів.
inline constexpr Vertex kNoVertex = std::numeric_limits<Vertex>::max();

// Результат алгоритму Дейкстри: відстані від source до кожної вершини
// (kInfinity для недосяжних) та масив попередників для відновлення
// маршруту.
struct ShortestPathTree
{
    Vertex source = 0;
    std::vector<Weight> distance;
    std::vector<Vertex> previous;
};

struct Route
{
    std::vector<Vertex> vertices;
    Weight length = 0;
};

// Алгоритм Дейкстри.
// Винятки: InvalidVertexError (source поза діапазоном),
//          NegativeWeightError (граф містить ребро з від'ємною вагою),
//          std::overflow_error (довжина шляху перевищує діапазон Weight).
ShortestPathTree dijkstra(const WeightedGraph& graph, Vertex source);

// Алгоритм Флойда–Воршелла (допускає від'ємні ваги).
// Винятки: NegativeCycleError, std::overflow_error.
std::vector<std::vector<Weight>> floydWarshall(const WeightedGraph& graph);

// Середня довжина найкоротшого шляху за всіма впорядкованими парами
// (i, j), i != j, для яких шлях існує (матриця Флойда–Воршелла).
// Винятки: std::invalid_argument (порожня або неквадратна матриця),
//          std::domain_error (немає жодної досяжної пари – середнє не
//          визначене).
double averageShortestPathLength(const std::vector<std::vector<Weight>>& distances);

// Повертає true, якщо target досяжна з tree.source. Відсутність шляху
// не є помилкою для цієї функції.
// Виняток: std::out_of_range, якщо target не є індексом дерева.
bool isReachable(const ShortestPathTree& tree, Vertex target);

// Відновлення маршруту source -> target за масивом попередників.
// Винятки: std::out_of_range (некоректний індекс у відновленні
//          маршруту: target або значення в previous поза межами),
//          PathNotFoundError (target недосяжна).
std::vector<Vertex> reconstructPath(const ShortestPathTree& tree, Vertex target);

// Верхній рівень ланцюжка викликів:
//   findShortestRoute -> computeRoute (перехоплення, діагностика, throw;)
//                     -> dijkstra / reconstructPath (виникнення винятку).
Route findShortestRoute(const WeightedGraph& graph, Vertex source, Vertex target);
