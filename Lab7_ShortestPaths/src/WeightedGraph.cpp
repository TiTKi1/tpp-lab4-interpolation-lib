#include "WeightedGraph.h"

#include "GraphExceptions.h"

#include <stdexcept>
#include <string>
#include <utility>

WeightedGraph::WeightedGraph(std::size_t vertexCount, bool directed)
    : vertexCount_(vertexCount), directed_(directed)
{
    if (vertexCount == 0)
    {
        throw std::invalid_argument("Кількість вершин графа має бути додатною");
    }
    if (vertexCount > kMaxVertices)
    {
        throw std::invalid_argument("Кількість вершин " + std::to_string(vertexCount) +
                                    " перевищує допустиму межу " + std::to_string(kMaxVertices));
    }
}

void WeightedGraph::validateVertex(Vertex vertex, const char* parameter) const
{
    if (vertex >= vertexCount_)
    {
        throw InvalidVertexError(parameter, vertex, vertexCount_);
    }
}

void WeightedGraph::validateWeight(Weight weight)
{
    if (weight == kInfinity || weight == std::numeric_limits<Weight>::min())
    {
        throw std::invalid_argument("Вага ребра має зарезервоване значення " + std::to_string(weight));
    }
}

void WeightedGraph::validateEdge(const Edge& edge) const
{
    validateVertex(edge.from, "from");
    validateVertex(edge.to, "to");
    validateWeight(edge.weight);
}

void WeightedGraph::addEdge(Vertex from, Vertex to, Weight weight)
{
    const Edge edge{from, to, weight};
    validateEdge(edge);     // перевірка до зміни стану
    edges_.push_back(edge); // фіксація: або успішно, або вектор не змінено
}

void WeightedGraph::replaceEdges(const std::vector<Edge>& newEdges)
{
    // 1. Prepare: перевірити всі вершини й ваги та підготувати новий стан
    //    у тимчасовому векторі. Поле edges_ тут не змінюється.
    std::vector<Edge> prepared;
    prepared.reserve(newEdges.size());
    for (const Edge& edge : newEdges)
    {
        validateEdge(edge);
        prepared.push_back(edge);
    }

    // 2. Commit: обмін вмістом векторів не генерує винятків.
    edges_.swap(prepared);
}

std::size_t WeightedGraph::vertexCount() const noexcept
{
    return vertexCount_;
}

std::size_t WeightedGraph::edgeCount() const noexcept
{
    return edges_.size();
}

bool WeightedGraph::isDirected() const noexcept
{
    return directed_;
}

const std::vector<Edge>& WeightedGraph::edges() const noexcept
{
    return edges_;
}

bool WeightedGraph::hasNegativeWeights() const noexcept
{
    for (const Edge& edge : edges_)
    {
        if (edge.weight < 0)
        {
            return true;
        }
    }
    return false;
}

void WeightedGraph::swap(WeightedGraph& other) noexcept
{
    std::swap(vertexCount_, other.vertexCount_);
    std::swap(directed_, other.directed_);
    edges_.swap(other.edges_);
}

void swap(WeightedGraph& lhs, WeightedGraph& rhs) noexcept
{
    lhs.swap(rhs);
}
