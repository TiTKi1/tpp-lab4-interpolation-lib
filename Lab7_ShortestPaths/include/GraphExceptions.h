#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>

// Ієрархія користувацьких винятків бібліотеки ShortestPathsLib.
//
// std::runtime_error
// └── GraphError
//     ├── InvalidVertexError   – номер вершини поза [0, vertexCount)
//     ├── NegativeWeightError  – від'ємна вага ребра для алгоритму Дейкстри
//     ├── PathNotFoundError    – між вершинами не існує шляху
//     └── NegativeCycleError   – цикл від'ємної ваги (Флойд–Воршелл)
//
// Кожен похідний клас зберігає діагностичні дані, доступні через
// noexcept-методи. Повідомлення зберігає std::runtime_error, тому what()
// не перевизначається.

class GraphError : public std::runtime_error
{
public:
    explicit GraphError(const std::string& message);
};

// Сценарій 1: недопустима вершина.
class InvalidVertexError : public GraphError
{
public:
    InvalidVertexError(const std::string& parameter, std::size_t vertex, std::size_t vertexCount);

    const std::string& parameter() const noexcept { return parameter_; }
    std::size_t vertex() const noexcept { return vertex_; }
    std::size_t vertexCount() const noexcept { return vertexCount_; }

private:
    std::string parameter_;
    std::size_t vertex_;
    std::size_t vertexCount_;
};

// Сценарій 2: від'ємна вага ребра для алгоритму Дейкстри.
class NegativeWeightError : public GraphError
{
public:
    NegativeWeightError(std::size_t from, std::size_t to, long long weight);

    std::size_t from() const noexcept { return from_; }
    std::size_t to() const noexcept { return to_; }
    long long weight() const noexcept { return weight_; }

private:
    std::size_t from_;
    std::size_t to_;
    long long weight_;
};

// Сценарій 3: шлях між вершинами відсутній.
class PathNotFoundError : public GraphError
{
public:
    PathNotFoundError(std::size_t source, std::size_t target);

    std::size_t source() const noexcept { return source_; }
    std::size_t target() const noexcept { return target_; }

private:
    std::size_t source_;
    std::size_t target_;
};

// Додатковий сценарій: цикл від'ємної ваги, за якого найкоротші шляхи
// не визначені (алгоритм Флойда–Воршелла).
class NegativeCycleError : public GraphError
{
public:
    explicit NegativeCycleError(std::size_t vertex);

    std::size_t vertex() const noexcept { return vertex_; }

private:
    std::size_t vertex_;
};
