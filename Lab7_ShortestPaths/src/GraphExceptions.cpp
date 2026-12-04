#include "GraphExceptions.h"

GraphError::GraphError(const std::string& message)
    : std::runtime_error(message)
{
}

InvalidVertexError::InvalidVertexError(const std::string& parameter, std::size_t vertex,
                                       std::size_t vertexCount)
    : GraphError("Недопустима вершина " + parameter + " = " + std::to_string(vertex) +
                 " (допустимий діапазон: 0.." + std::to_string(vertexCount == 0 ? 0 : vertexCount - 1) + ")"),
      parameter_(parameter),
      vertex_(vertex),
      vertexCount_(vertexCount)
{
}

NegativeWeightError::NegativeWeightError(std::size_t from, std::size_t to, long long weight)
    : GraphError("Від'ємна вага ребра " + std::to_string(from) + " -> " + std::to_string(to) +
                 " (w = " + std::to_string(weight) + ") недопустима для алгоритму Дейкстри"),
      from_(from),
      to_(to),
      weight_(weight)
{
}

PathNotFoundError::PathNotFoundError(std::size_t source, std::size_t target)
    : GraphError("Шлях з вершини " + std::to_string(source) + " до вершини " +
                 std::to_string(target) + " відсутній"),
      source_(source),
      target_(target)
{
}

NegativeCycleError::NegativeCycleError(std::size_t vertex)
    : GraphError("Граф містить цикл від'ємної ваги через вершину " + std::to_string(vertex)),
      vertex_(vertex)
{
}
