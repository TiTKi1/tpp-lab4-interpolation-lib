#pragma once

#include <cstddef>
#include <limits>
#include <vector>

using Vertex = std::size_t;
using Weight = long long;

// Значення "нескінченність" для недосяжних вершин. Зарезервоване: не може
// бути вагою ребра.
inline constexpr Weight kInfinity = std::numeric_limits<Weight>::max();

struct Edge
{
    Vertex from;
    Vertex to;
    Weight weight;

    bool operator==(const Edge&) const = default;
};

// Зважений граф, заданий кількістю вершин і списком ребер.
//
// Інваріанти (виконуються для кожного об'єкта в будь-який момент,
// доступний через публічний інтерфейс):
//   1) 1 <= vertexCount() <= kMaxVertices;
//   2) для кожного ребра from < vertexCount() і to < vertexCount();
//   3) вага кожного ребра не є зарезервованим значенням
//      (kInfinity або std::numeric_limits<Weight>::min()).
class WeightedGraph
{
public:
    // Обмеження обчислювальних ресурсів (матриця Флойда–Воршелла має
    // розмір V^2).
    static constexpr std::size_t kMaxVertices = 2000;

    // Гарантія: strong (якщо кидає std::invalid_argument, об'єкт не
    // створюється).
    explicit WeightedGraph(std::size_t vertexCount, bool directed = true);

    // Гарантія: strong. Кидає InvalidVertexError або std::invalid_argument
    // до зміни стану; push_back для тривіально копійовного Edge або
    // успішний, або не змінює вектор.
    void addEdge(Vertex from, Vertex to, Weight weight);

    // Гарантія: strong (prepare-then-commit). Усі ребра перевіряються й
    // копіюються в тимчасовий вектор, після чого стан фіксується
    // noexcept-операцією swap(). Якщо хоча б одне ребро некоректне, граф
    // не змінюється.
    void replaceEdges(const std::vector<Edge>& newEdges);

    // Гарантія: strong. Кидає InvalidVertexError, якщо вершина поза
    // діапазоном; стан не змінює.
    void validateVertex(Vertex vertex, const char* parameter) const;

    // Гарантія: nothrow.
    std::size_t vertexCount() const noexcept;
    std::size_t edgeCount() const noexcept;
    bool isDirected() const noexcept;
    const std::vector<Edge>& edges() const noexcept;
    bool hasNegativeWeights() const noexcept;

    // Гарантія: nothrow. Обмін станом двох графів.
    void swap(WeightedGraph& other) noexcept;

private:
    static void validateWeight(Weight weight);
    void validateEdge(const Edge& edge) const;

    std::size_t vertexCount_;
    bool directed_;
    std::vector<Edge> edges_;
};

void swap(WeightedGraph& lhs, WeightedGraph& rhs) noexcept;
