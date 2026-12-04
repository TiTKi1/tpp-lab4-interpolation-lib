#include "GraphExceptions.h"
#include "ShortestPaths.h"
#include "WeightedGraph.h"

#include <gtest/gtest.h>

#include <ostream>
#include <stdexcept>
#include <utility>
#include <vector>

// Зрозуміле виведення ребер у діагностиці Google Test.
void PrintTo(const Edge& edge, std::ostream* os)
{
    *os << edge.from << "->" << edge.to << '(' << edge.weight << ')';
}

namespace
{

// Граф із демонстраційної програми: 7 вершин, вершина 6 ізольована.
WeightedGraph makeCityGraph()
{
    WeightedGraph graph(7);
    graph.replaceEdges({
        {0, 1, 7}, {0, 2, 9}, {0, 5, 14}, {1, 2, 10}, {1, 3, 15},
        {2, 3, 11}, {2, 5, 2}, {3, 4, 6}, {5, 4, 9},
    });
    return graph;
}

} // namespace

// ===================== Основні операції =====================

TEST(WeightedGraphTest, CreatesGraphWithGivenVertexCount)
{
    WeightedGraph graph(5, false);
    EXPECT_EQ(graph.vertexCount(), 5u);
    EXPECT_EQ(graph.edgeCount(), 0u);
    EXPECT_FALSE(graph.isDirected());
}

TEST(ShortestPathsTest, DijkstraComputesDistances)
{
    const ShortestPathTree tree = dijkstra(makeCityGraph(), 0);
    const std::vector<Weight> expected{0, 7, 9, 20, 20, 11, kInfinity};
    EXPECT_EQ(tree.distance, expected);
    EXPECT_EQ(tree.source, 0u);
}

TEST(ShortestPathsTest, DijkstraOnUndirectedGraphUsesBothDirections)
{
    WeightedGraph graph(3, false);
    graph.addEdge(0, 1, 4);
    graph.addEdge(1, 2, 1);
    const ShortestPathTree tree = dijkstra(graph, 2);
    EXPECT_EQ(tree.distance[0], 5);
    EXPECT_EQ(tree.distance[1], 1);
}

TEST(ShortestPathsTest, ReconstructPathReturnsShortestRoute)
{
    const ShortestPathTree tree = dijkstra(makeCityGraph(), 0);
    const std::vector<Vertex> expected{0, 2, 5, 4};
    EXPECT_EQ(reconstructPath(tree, 4), expected);
}

TEST(ShortestPathsTest, FindShortestRouteReturnsVerticesAndLength)
{
    const Route route = findShortestRoute(makeCityGraph(), 0, 3);
    const std::vector<Vertex> expected{0, 2, 3};
    EXPECT_EQ(route.vertices, expected);
    EXPECT_EQ(route.length, 20);
}

TEST(ShortestPathsTest, FloydWarshallMatchesDijkstra)
{
    const WeightedGraph graph = makeCityGraph();
    const auto matrix = floydWarshall(graph);
    for (Vertex s = 0; s < graph.vertexCount(); ++s)
    {
        const ShortestPathTree tree = dijkstra(graph, s);
        EXPECT_EQ(matrix[s], tree.distance) << "source = " << s;
    }
}

TEST(ShortestPathsTest, FloydWarshallSupportsNegativeWeightsWithoutCycles)
{
    WeightedGraph graph(3);
    graph.replaceEdges({{0, 1, 4}, {1, 2, -3}, {0, 2, 5}});
    const auto matrix = floydWarshall(graph);
    EXPECT_EQ(matrix[0][2], 1);
}

TEST(ShortestPathsTest, AverageShortestPathLengthWithTolerance)
{
    WeightedGraph graph(3);
    graph.replaceEdges({{0, 1, 1}, {0, 2, 2}, {1, 2, 1}});
    // Досяжні пари: (0,1)=1, (0,2)=2, (1,2)=1 -> середнє 4/3.
    EXPECT_NEAR(averageShortestPathLength(floydWarshall(graph)), 4.0 / 3.0, 1e-12);
}

TEST(ShortestPathsTest, IsReachableReturnsFalseInsteadOfThrowing)
{
    const ShortestPathTree tree = dijkstra(makeCityGraph(), 0);
    EXPECT_TRUE(isReachable(tree, 4));
    EXPECT_FALSE(isReachable(tree, 6));
}

// ===================== Граничні значення =====================

TEST(BoundaryTest, VertexCountLimits)
{
    EXPECT_NO_THROW({ WeightedGraph g(1); });
    EXPECT_NO_THROW({ WeightedGraph g(WeightedGraph::kMaxVertices); });
    EXPECT_THROW({ WeightedGraph g(0); }, std::invalid_argument);
    EXPECT_THROW({ WeightedGraph g(WeightedGraph::kMaxVertices + 1); }, std::invalid_argument);
}

TEST(BoundaryTest, LastVertexIsValidNextIsNot)
{
    WeightedGraph graph(4);
    EXPECT_NO_THROW(graph.addEdge(0, 3, 1));
    EXPECT_THROW(graph.addEdge(0, 4, 1), InvalidVertexError);
}

TEST(BoundaryTest, SingleVertexGraphRouteToItself)
{
    WeightedGraph graph(1);
    const Route route = findShortestRoute(graph, 0, 0);
    EXPECT_EQ(route.vertices, std::vector<Vertex>{0});
    EXPECT_EQ(route.length, 0);
}

TEST(BoundaryTest, ZeroWeightEdgesAreAllowed)
{
    WeightedGraph graph(3);
    graph.replaceEdges({{0, 1, 0}, {1, 2, 0}});
    EXPECT_EQ(dijkstra(graph, 0).distance[2], 0);
}

TEST(BoundaryTest, MaximalPathLengthWithoutOverflow)
{
    WeightedGraph graph(2);
    graph.addEdge(0, 1, kInfinity - 1); // найбільша допустима довжина
    EXPECT_EQ(dijkstra(graph, 0).distance[1], kInfinity - 1);
}

// ===================== Сценарії помилок =====================

TEST(ErrorTest, InvalidSourceVertexThrowsInvalidVertexError)
{
    const WeightedGraph graph = makeCityGraph();
    try
    {
        dijkstra(graph, 42);
        FAIL() << "очікувався InvalidVertexError";
    }
    catch (const InvalidVertexError& e)
    {
        EXPECT_EQ(e.parameter(), "source");
        EXPECT_EQ(e.vertex(), 42u);
        EXPECT_EQ(e.vertexCount(), 7u);
    }
}

TEST(ErrorTest, NegativeWeightRejectedByDijkstra)
{
    WeightedGraph graph(3);
    graph.addEdge(0, 1, 4);
    graph.addEdge(1, 2, -3);
    EXPECT_THROW(dijkstra(graph, 0), NegativeWeightError);
}

TEST(ErrorTest, MissingPathThrowsPathNotFoundThroughRethrowChain)
{
    // Виняток виникає в reconstructPath, перехоплюється в computeRoute
    // і повторно генерується через throw; – тип має зберегтися.
    EXPECT_THROW(findShortestRoute(makeCityGraph(), 0, 6), PathNotFoundError);
}

TEST(ErrorTest, InvalidTargetThrowsInvalidVertexError)
{
    EXPECT_THROW(findShortestRoute(makeCityGraph(), 0, 7), InvalidVertexError);
}

TEST(ErrorTest, InvalidIndexInRouteReconstructionThrowsOutOfRange)
{
    const ShortestPathTree tree = dijkstra(makeCityGraph(), 0);
    EXPECT_THROW(reconstructPath(tree, 100), std::out_of_range);
}

TEST(ErrorTest, CorruptedPredecessorIndexThrowsOutOfRange)
{
    ShortestPathTree tree = dijkstra(makeCityGraph(), 0);
    tree.previous[4] = 99; // некоректний індекс усередині маршруту
    EXPECT_THROW(reconstructPath(tree, 4), std::out_of_range);
}

TEST(ErrorTest, PathLengthOverflowThrowsOverflowError)
{
    WeightedGraph graph(3);
    graph.addEdge(0, 1, kInfinity / 2 + 1);
    graph.addEdge(1, 2, kInfinity / 2 + 1);
    EXPECT_THROW(dijkstra(graph, 0), std::overflow_error);
}

TEST(ErrorTest, NegativeCycleDetectedByFloydWarshall)
{
    WeightedGraph graph(3);
    graph.replaceEdges({{0, 1, 1}, {1, 2, -2}, {2, 0, -1}});
    EXPECT_THROW(floydWarshall(graph), NegativeCycleError);
}

TEST(ErrorTest, ReservedWeightIsRejected)
{
    WeightedGraph graph(2);
    EXPECT_THROW(graph.addEdge(0, 1, kInfinity), std::invalid_argument);
}

TEST(ErrorTest, AverageLengthUndefinedWithoutPaths)
{
    const WeightedGraph graph(3);
    EXPECT_THROW(averageShortestPathLength(floydWarshall(graph)), std::domain_error);
}

TEST(ErrorTest, CustomExceptionsFormHierarchy)
{
    EXPECT_THROW(throw PathNotFoundError(0, 1), GraphError);
    EXPECT_THROW(throw NegativeWeightError(0, 1, -1), std::runtime_error);
    EXPECT_THROW(throw InvalidVertexError("v", 5, 3), std::exception);
}

// ===================== Інваріанти =====================

TEST(InvariantTest, EdgesAlwaysReferenceExistingVertices)
{
    WeightedGraph graph(4);
    graph.addEdge(0, 1, 1);
    EXPECT_THROW(graph.addEdge(1, 10, 1), InvalidVertexError);
    EXPECT_THROW(graph.replaceEdges({{0, 1, 1}, {7, 0, 1}}), InvalidVertexError);
    for (const Edge& e : graph.edges())
    {
        EXPECT_LT(e.from, graph.vertexCount());
        EXPECT_LT(e.to, graph.vertexCount());
    }
}

TEST(InvariantTest, HasNegativeWeightsReflectsCurrentEdges)
{
    WeightedGraph graph(3);
    graph.addEdge(0, 1, 2);
    EXPECT_FALSE(graph.hasNegativeWeights());
    graph.addEdge(1, 2, -1);
    EXPECT_TRUE(graph.hasNegativeWeights());
}

// ===================== Strong-гарантія =====================

TEST(StrongGuaranteeTest, FailedReplaceEdgesKeepsAllEdges)
{
    WeightedGraph graph(4);
    graph.replaceEdges({{0, 1, 5}, {1, 2, 3}, {2, 3, 1}});
    const std::vector<Edge> before = graph.edges();

    // Перші два ребра коректні, третє містить недопустиму вершину.
    EXPECT_THROW(graph.replaceEdges({{0, 2, 1}, {2, 3, 2}, {3, 9, 4}}), InvalidVertexError);

    ASSERT_EQ(graph.edgeCount(), before.size());
    EXPECT_EQ(graph.edges(), before);
    EXPECT_EQ(graph.vertexCount(), 4u);
}

TEST(StrongGuaranteeTest, ReservedWeightInBatchKeepsAllEdges)
{
    WeightedGraph graph(3);
    graph.replaceEdges({{0, 1, 1}});
    const std::vector<Edge> before = graph.edges();

    EXPECT_THROW(graph.replaceEdges({{1, 2, 2}, {0, 2, kInfinity}}), std::invalid_argument);
    EXPECT_EQ(graph.edges(), before);
}

TEST(StrongGuaranteeTest, FailedAddEdgeKeepsState)
{
    WeightedGraph graph(3);
    graph.addEdge(0, 1, 1);
    const std::vector<Edge> before = graph.edges();
    EXPECT_THROW(graph.addEdge(2, 3, 1), InvalidVertexError);
    EXPECT_EQ(graph.edges(), before);
}

TEST(StrongGuaranteeTest, SuccessfulReplaceEdgesReplacesWholeSet)
{
    WeightedGraph graph(3);
    graph.replaceEdges({{0, 1, 1}, {1, 2, 1}});
    graph.replaceEdges({{0, 2, 7}});
    const std::vector<Edge> expected{{0, 2, 7}};
    EXPECT_EQ(graph.edges(), expected);
}

// noexcept-гарантії перевіряються на етапі компіляції.
static_assert(noexcept(std::declval<const WeightedGraph&>().vertexCount()));
static_assert(noexcept(std::declval<const WeightedGraph&>().edges()));
static_assert(noexcept(std::declval<WeightedGraph&>().swap(std::declval<WeightedGraph&>())));
