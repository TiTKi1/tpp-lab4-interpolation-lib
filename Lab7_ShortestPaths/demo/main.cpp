// Демонстраційна програма ShortestPathsDemo (лабораторна робота №7,
// варіант 10 «Найкоротші шляхи»).

#include "GraphExceptions.h"
#include "ScopeLogger.h"
#include "ShortestPaths.h"
#include "WeightedGraph.h"

#include <exception>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace
{

std::string distanceToString(Weight d)
{
    return d == kInfinity ? std::string("inf") : std::to_string(d);
}

std::string routeToString(const std::vector<Vertex>& vertices)
{
    std::string s;
    for (std::size_t i = 0; i < vertices.size(); ++i)
    {
        s += (i ? " -> " : "") + std::to_string(vertices[i]);
    }
    return s;
}

void printEdges(const WeightedGraph& graph)
{
    std::cout << "  ребер: " << graph.edgeCount() << " {";
    for (const Edge& e : graph.edges())
    {
        std::cout << ' ' << e.from << "->" << e.to << '(' << e.weight << ')';
    }
    std::cout << " }\n";
}

// Тестовий граф: 7 вершин, вершина 6 ізольована (недосяжна).
WeightedGraph makeCityGraph()
{
    WeightedGraph graph(7);
    graph.replaceEdges({
        {0, 1, 7}, {0, 2, 9}, {0, 5, 14}, {1, 2, 10}, {1, 3, 15},
        {2, 3, 11}, {2, 5, 2}, {3, 4, 6}, {5, 4, 9},
    });
    return graph;
}

// Виконує сценарій і перехоплює винятки від найбільш спеціалізованого
// типу до найзагальнішого (за константним посиланням).
void runScenario(const std::string& title, const std::function<void()>& action)
{
    std::cout << "\n> " << title << '\n';
    try
    {
        action();
        std::cout << "  виконано без помилок\n";
    }
    catch (const InvalidVertexError& e)
    {
        std::cout << "  InvalidVertexError: " << e.what() << "\n    parameter=" << e.parameter()
                  << ", vertex=" << e.vertex() << ", vertexCount=" << e.vertexCount() << '\n';
    }
    catch (const NegativeWeightError& e)
    {
        std::cout << "  NegativeWeightError: " << e.what() << "\n    edge=" << e.from() << "->" << e.to()
                  << ", weight=" << e.weight() << '\n';
    }
    catch (const PathNotFoundError& e)
    {
        std::cout << "  PathNotFoundError: " << e.what() << "\n    source=" << e.source()
                  << ", target=" << e.target() << '\n';
    }
    catch (const NegativeCycleError& e)
    {
        std::cout << "  NegativeCycleError: " << e.what() << '\n';
    }
    catch (const GraphError& e)
    {
        std::cout << "  GraphError: " << e.what() << '\n';
    }
    catch (const std::out_of_range& e)
    {
        std::cout << "  std::out_of_range: " << e.what() << '\n';
    }
    catch (const std::overflow_error& e)
    {
        std::cout << "  std::overflow_error: " << e.what() << '\n';
    }
    catch (const std::invalid_argument& e)
    {
        std::cout << "  std::invalid_argument: " << e.what() << '\n';
    }
    catch (const std::exception& e)
    {
        std::cout << "  std::exception: " << e.what() << '\n';
    }
}

void demonstrateBasicUsage()
{
    std::cout << "=== 1. Основні операції бібліотеки ===\n";
    const WeightedGraph graph = makeCityGraph();
    std::cout << "Граф: вершин=" << graph.vertexCount() << '\n';
    printEdges(graph);

    const ShortestPathTree tree = dijkstra(graph, 0);
    std::cout << "Дейкстра з вершини 0, відстані:";
    for (Vertex v = 0; v < graph.vertexCount(); ++v)
    {
        std::cout << ' ' << v << ':' << distanceToString(tree.distance[v]);
    }
    std::cout << '\n';
    std::cout << "Вершина 6 досяжна: " << std::boolalpha << isReachable(tree, 6) << '\n';

    const Route route = findShortestRoute(graph, 0, 4);
    std::cout << "Маршрут 0 -> 4: " << routeToString(route.vertices) << " (довжина " << route.length << ")\n";

    const auto matrix = floydWarshall(graph);
    std::cout << "Флойд–Воршелл: d[1][4]=" << distanceToString(matrix[1][4])
              << ", d[4][0]=" << distanceToString(matrix[4][0]) << '\n';
}

void demonstrateErrorScenarios()
{
    std::cout << "\n=== 2. Сценарії помилок (варіант 10) ===";
    const WeightedGraph graph = makeCityGraph();

    runScenario("1) Недопустима вершина: dijkstra(graph, 42)", [&] { dijkstra(graph, 42); });

    runScenario("2) Від'ємна вага для Дейкстри", [] {
        WeightedGraph g(3);
        g.addEdge(0, 1, 4);
        g.addEdge(1, 2, -3);
        dijkstra(g, 0);
    });

    runScenario("3) Відсутній шлях: findShortestRoute(graph, 0, 6)",
                [&] { findShortestRoute(graph, 0, 6); });

    runScenario("4) Некоректний індекс у відновленні маршруту: reconstructPath(tree, 100)", [&] {
        const ShortestPathTree tree = dijkstra(graph, 0);
        reconstructPath(tree, 100);
    });

    runScenario("5) Переповнення довжини шляху", [] {
        WeightedGraph g(3);
        g.addEdge(0, 1, kInfinity / 2 + 1);
        g.addEdge(1, 2, kInfinity / 2 + 1);
        dijkstra(g, 0);
    });

    runScenario("Додатково: цикл від'ємної ваги (Флойд–Воршелл)", [] {
        WeightedGraph g(3);
        g.replaceEdges({{0, 1, 1}, {1, 2, -2}, {2, 0, -1}});
        floydWarshall(g);
    });

    runScenario("Додатково: граф із 0 вершин", [] { WeightedGraph g(0); });
}

void demonstrateStrongGuarantee()
{
    std::cout << "\n=== 3. Strong-гарантія replaceEdges() ===\n";
    WeightedGraph graph(4);
    graph.replaceEdges({{0, 1, 5}, {1, 2, 3}, {2, 3, 1}});
    std::cout << "До операції:\n";
    printEdges(graph);

    try
    {
        // Останнє ребро містить недопустиму вершину 9.
        graph.replaceEdges({{0, 2, 1}, {2, 3, 2}, {3, 9, 4}});
    }
    catch (const InvalidVertexError& e)
    {
        std::cout << "Заміну відхилено: " << e.what() << '\n';
    }
    std::cout << "Після невдалої операції (стан не змінився):\n";
    printEdges(graph);

    graph.replaceEdges({{0, 2, 1}, {2, 3, 2}});
    std::cout << "Після успішної заміни:\n";
    printEdges(graph);
}

// --- Розкручування стека: три рівні викликів зі ScopeLogger -------------

void levelThree()
{
    ScopeLogger logger("levelThree");
    WeightedGraph g(3);
    g.addEdge(0, 1, 2);
    g.addEdge(1, 2, -5);
    std::cout << "levelThree: виклик dijkstra для графа з від'ємною вагою\n";
    dijkstra(g, 0);
    std::cout << "levelThree: цей рядок не виконується\n";
}

void levelTwo()
{
    ScopeLogger logger("levelTwo");
    try
    {
        levelThree();
    }
    catch (const GraphError& e)
    {
        std::cout << "[LOG] levelTwo перехопив: " << e.what() << " -> throw;\n";
        throw;
    }
}

void levelOne()
{
    ScopeLogger logger("levelOne");
    levelTwo();
    std::cout << "levelOne: цей рядок не виконується\n";
}

void demonstrateStackUnwinding()
{
    std::cout << "\n=== 4. Розкручування стека (ScopeLogger) ===\n";
    try
    {
        levelOne();
    }
    catch (const NegativeWeightError& e)
    {
        std::cout << "[MAIN] перехоплено NegativeWeightError (тип збережено після throw;): "
                  << "ребро " << e.from() << "->" << e.to() << ", w=" << e.weight() << '\n';
    }
    catch (const std::exception& e)
    {
        std::cout << "[MAIN] std::exception: " << e.what() << '\n';
    }
    std::cout << "Програма продовжує роботу\n";
}

} // namespace

int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    try
    {
        demonstrateBasicUsage();
        demonstrateErrorScenarios();
        demonstrateStrongGuarantee();
        demonstrateStackUnwinding();
    }
    catch (const std::exception& e)
    {
        std::cerr << "Неочікувана помилка: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
