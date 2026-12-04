#include "ShortestPaths.h"

#include "GraphExceptions.h"

#include <algorithm>
#include <functional>
#include <iostream>
#include <queue>
#include <stdexcept>
#include <string>
#include <utility>

namespace
{

constexpr Weight kMinWeight = std::numeric_limits<Weight>::min();

// Безпечне додавання довжин шляхів. Результат kInfinity зарезервований
// для недосяжних вершин, тому будь-яка сума, що досягає або перевищує
// його (а також виходить за нижню межу), вважається переповненням.
Weight checkedAdd(Weight a, Weight b)
{
    if (b > 0 && a >= kInfinity - b)
    {
        throw std::overflow_error("Переповнення довжини шляху: " + std::to_string(a) + " + " +
                                  std::to_string(b));
    }
    if (b < 0 && a <= kMinWeight - b)
    {
        throw std::overflow_error("Переповнення довжини шляху (нижня межа): " + std::to_string(a) +
                                  " + " + std::to_string(b));
    }
    return a + b;
}

// Список суміжності: для неорієнтованого графа кожне ребро додається в
// обох напрямках.
std::vector<std::vector<std::pair<Vertex, Weight>>> buildAdjacency(const WeightedGraph& graph)
{
    std::vector<std::vector<std::pair<Vertex, Weight>>> adjacency(graph.vertexCount());
    for (const Edge& edge : graph.edges())
    {
        adjacency[edge.from].emplace_back(edge.to, edge.weight);
        if (!graph.isDirected())
        {
            adjacency[edge.to].emplace_back(edge.from, edge.weight);
        }
    }
    return adjacency;
}

// Проміжний рівень ланцюжка: перехоплює виняток нижнього рівня,
// виводить додаткову діагностику та повторно генерує ТОЙ САМИЙ об'єкт
// винятку оператором throw; (без зрізання типу).
Route computeRoute(const WeightedGraph& graph, Vertex source, Vertex target)
{
    try
    {
        graph.validateVertex(target, "target");
        const ShortestPathTree tree = dijkstra(graph, source);
        Route route;
        route.vertices = reconstructPath(tree, target);
        route.length = tree.distance[target];
        return route;
    }
    catch (const GraphError& error)
    {
        std::cerr << "[computeRoute] маршрут " << source << " -> " << target
                  << " не побудовано (GraphError): " << error.what() << '\n';
        throw;
    }
    catch (const std::exception& error)
    {
        std::cerr << "[computeRoute] маршрут " << source << " -> " << target
                  << " не побудовано (std::exception): " << error.what() << '\n';
        throw;
    }
}

} // namespace

ShortestPathTree dijkstra(const WeightedGraph& graph, Vertex source)
{
    graph.validateVertex(source, "source");

    for (const Edge& edge : graph.edges())
    {
        if (edge.weight < 0)
        {
            throw NegativeWeightError(edge.from, edge.to, edge.weight);
        }
    }

    const std::size_t n = graph.vertexCount();
    const auto adjacency = buildAdjacency(graph);

    ShortestPathTree tree;
    tree.source = source;
    tree.distance.assign(n, kInfinity);
    tree.previous.assign(n, kNoVertex);
    tree.distance[source] = 0;

    using QueueItem = std::pair<Weight, Vertex>;
    std::priority_queue<QueueItem, std::vector<QueueItem>, std::greater<>> queue;
    queue.emplace(0, source);

    while (!queue.empty())
    {
        const auto [dist, u] = queue.top();
        queue.pop();
        if (dist != tree.distance[u])
        {
            continue; // застарілий запис черги
        }
        for (const auto& [v, w] : adjacency[u])
        {
            const Weight candidate = checkedAdd(dist, w);
            if (candidate < tree.distance[v])
            {
                tree.distance[v] = candidate;
                tree.previous[v] = u;
                queue.emplace(candidate, v);
            }
        }
    }
    return tree;
}

std::vector<std::vector<Weight>> floydWarshall(const WeightedGraph& graph)
{
    const std::size_t n = graph.vertexCount();
    std::vector<std::vector<Weight>> d(n, std::vector<Weight>(n, kInfinity));
    for (std::size_t i = 0; i < n; ++i)
    {
        d[i][i] = 0;
    }
    for (const Edge& edge : graph.edges())
    {
        d[edge.from][edge.to] = std::min(d[edge.from][edge.to], edge.weight);
        if (!graph.isDirected())
        {
            d[edge.to][edge.from] = std::min(d[edge.to][edge.from], edge.weight);
        }
    }

    for (std::size_t k = 0; k < n; ++k)
    {
        for (std::size_t i = 0; i < n; ++i)
        {
            if (d[i][k] == kInfinity)
            {
                continue;
            }
            for (std::size_t j = 0; j < n; ++j)
            {
                if (d[k][j] == kInfinity)
                {
                    continue;
                }
                const Weight candidate = checkedAdd(d[i][k], d[k][j]);
                if (candidate < d[i][j])
                {
                    d[i][j] = candidate;
                }
            }
        }
    }

    for (std::size_t i = 0; i < n; ++i)
    {
        if (d[i][i] < 0)
        {
            throw NegativeCycleError(i);
        }
    }
    return d;
}

double averageShortestPathLength(const std::vector<std::vector<Weight>>& distances)
{
    if (distances.empty())
    {
        throw std::invalid_argument("Матриця відстаней порожня");
    }
    for (const auto& row : distances)
    {
        if (row.size() != distances.size())
        {
            throw std::invalid_argument("Матриця відстаней не є квадратною");
        }
    }

    // Сума в long double не переповнюється для допустимих ваг і кількості
    // вершин (<= kMaxVertices).
    long double sum = 0.0L;
    std::size_t pairs = 0;
    for (std::size_t i = 0; i < distances.size(); ++i)
    {
        for (std::size_t j = 0; j < distances.size(); ++j)
        {
            if (i != j && distances[i][j] != kInfinity)
            {
                sum += static_cast<long double>(distances[i][j]);
                ++pairs;
            }
        }
    }
    if (pairs == 0)
    {
        throw std::domain_error("Немає жодної пари вершин зі шляхом - середня довжина не визначена");
    }
    return static_cast<double>(sum / static_cast<long double>(pairs));
}

bool isReachable(const ShortestPathTree& tree, Vertex target)
{
    if (target >= tree.distance.size())
    {
        throw std::out_of_range("Некоректний індекс вершини " + std::to_string(target) +
                                " у дереві найкоротших шляхів");
    }
    return tree.distance[target] != kInfinity;
}

std::vector<Vertex> reconstructPath(const ShortestPathTree& tree, Vertex target)
{
    if (target >= tree.previous.size() || target >= tree.distance.size())
    {
        throw std::out_of_range("Некоректний індекс у відновленні маршруту: target = " +
                                std::to_string(target));
    }
    if (tree.distance[target] == kInfinity)
    {
        throw PathNotFoundError(tree.source, target);
    }

    std::vector<Vertex> path;
    Vertex current = target;
    // Шлях не може містити більше вершин, ніж є в графі; обмеження
    // захищає від зациклення на пошкодженому масиві previous.
    for (std::size_t steps = 0; steps <= tree.previous.size(); ++steps)
    {
        path.push_back(current);
        if (current == tree.source)
        {
            std::reverse(path.begin(), path.end());
            return path;
        }
        const Vertex next = tree.previous[current];
        if (next >= tree.previous.size())
        {
            throw std::out_of_range("Некоректний індекс у відновленні маршруту: previous[" +
                                    std::to_string(current) + "] = " +
                                    (next == kNoVertex ? std::string("none") : std::to_string(next)));
        }
        current = next;
    }
    throw std::out_of_range("Некоректний масив попередників: виявлено цикл під час відновлення маршруту");
}

Route findShortestRoute(const WeightedGraph& graph, Vertex source, Vertex target)
{
    // Верхній рівень бібліотеки винятки не перехоплює: вони поширюються
    // до коду, що викликає бібліотеку.
    return computeRoute(graph, source, target);
}
