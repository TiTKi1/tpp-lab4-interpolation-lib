#include "InterpolationTask.h"

#include "InterpolationExceptions.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <utility>

namespace
{

// Рівень 1 (найнижчий): чиста перевірка вхідних даних. Кидає виняток
// одразу, щойно знайдено першу проблему.
void validateNodes(const std::vector<double>& xs, const std::vector<double>& ys)
{
    if (xs.empty() || ys.empty())
    {
        throw EmptyNodeSetError();
    }

    if (xs.size() != ys.size() || xs.size() < 2)
    {
        throw InvalidNodeCountError(xs.size(), ys.size(), 2);
    }

    for (std::size_t i = 0; i < xs.size(); ++i)
    {
        if (!std::isfinite(xs[i]))
        {
            throw NonFiniteValueError("xs", i, xs[i]);
        }
        if (!std::isfinite(ys[i]))
        {
            throw NonFiniteValueError("ys", i, ys[i]);
        }
    }

    for (std::size_t i = 0; i < xs.size(); ++i)
    {
        for (std::size_t j = i + 1; j < xs.size(); ++j)
        {
            if (xs[i] == xs[j])
            {
                throw DuplicateAbscissaError(xs[i], i, j);
            }
        }
    }
}

// Рівень 2 (проміжний): перехоплює виняток від validateNodes,
// виводить додаткову діагностику та повторно генерує той самий
// виняток за допомогою `throw;` (без втрати початкового типу).
void prepareNodeSet(std::vector<double>& xs, std::vector<double>& ys)
{
    try
    {
        validateNodes(xs, ys);
    }
    catch (const InterpolationError& error)
    {
        std::cerr << "[InterpolationTask] помилка перевірки вузлів: "
                  << error.what() << '\n';
        throw;
    }

    // Сортуємо пари (x, y) за зростанням x, щоб гарантувати інваріант
    // відсортованості вузлів для подальшої інтерполяції.
    std::vector<std::size_t> order(xs.size());
    for (std::size_t i = 0; i < order.size(); ++i)
    {
        order[i] = i;
    }
    std::sort(order.begin(), order.end(), [&xs](std::size_t a, std::size_t b)
    {
        return xs[a] < xs[b];
    });

    std::vector<double> sortedXs(xs.size());
    std::vector<double> sortedYs(ys.size());
    for (std::size_t i = 0; i < order.size(); ++i)
    {
        sortedXs[i] = xs[order[i]];
        sortedYs[i] = ys[order[i]];
    }

    xs = std::move(sortedXs);
    ys = std::move(sortedYs);
}

} // namespace

// Рівень 3 (найвищий у ланцюжку): конструктор викликає prepareNodeSet
// і не перехоплює виняток - він поширюється до коду, що створює
// об'єкт InterpolationTask.
InterpolationTask::InterpolationTask(std::vector<double> xs, std::vector<double> ys)
{
    prepareNodeSet(xs, ys);
    xs_ = std::move(xs);
    ys_ = std::move(ys);
}

void InterpolationTask::replaceNodes(std::vector<double> xs, std::vector<double> ys)
{
    // Strong-гарантія за ідіомою copy-and-swap: спочатку повністю
    // будуємо та перевіряємо тимчасовий об'єкт із НОВИХ даних (xs, ys
    // передані за значенням, тобто це вже копії аргументів виклику).
    // Якщо конструктор кине виняток під час перевірки, жодне поле
    // поточного об'єкта (xs_, ys_) ще не було змінено. Лише після
    // успішної побудови replacement виконується nothrow-обмін.
    InterpolationTask replacement(std::move(xs), std::move(ys));
    swap(replacement);
}

double InterpolationTask::interpolateLinear(double x, bool allowExtrapolation) const
{
    const double minX = xs_.front();
    const double maxX = xs_.back();

    if (!allowExtrapolation && (x < minX || x > maxX))
    {
        throw ExtrapolationNotSupportedError(x, minX, maxX);
    }

    if (xs_.size() == 1)
    {
        return ys_.front();
    }

    std::size_t i = 0;
    while (i < xs_.size() - 2 && x > xs_[i + 1])
    {
        ++i;
    }

    const double x0 = xs_[i];
    const double y0 = ys_[i];
    const double x1 = xs_[i + 1];
    const double y1 = ys_[i + 1];

    if (x1 == x0)
    {
        return y0;
    }

    const double t = (x - x0) / (x1 - x0);
    return y0 + t * (y1 - y0);
}

double InterpolationTask::interpolateLagrange(double x) const
{
    double result = 0.0;
    const std::size_t n = xs_.size();
    for (std::size_t i = 0; i < n; ++i)
    {
        double term = ys_[i];
        for (std::size_t j = 0; j < n; ++j)
        {
            if (j == i)
            {
                continue;
            }
            term *= (x - xs_[j]) / (xs_[i] - xs_[j]);
        }
        result += term;
    }
    return result;
}

std::size_t InterpolationTask::nodeCount() const noexcept
{
    return xs_.size();
}

const std::vector<double>& InterpolationTask::xs() const noexcept
{
    return xs_;
}

const std::vector<double>& InterpolationTask::ys() const noexcept
{
    return ys_;
}

double InterpolationTask::nodeX(std::size_t index) const
{
    // Використання стандартного типу винятку std::out_of_range,
    // як і вимагає індивідуальне завдання.
    return xs_.at(index);
}

double InterpolationTask::nodeY(std::size_t index) const
{
    return ys_.at(index);
}

void InterpolationTask::swap(InterpolationTask& other) noexcept
{
    xs_.swap(other.xs_);
    ys_.swap(other.ys_);
}

void swap(InterpolationTask& lhs, InterpolationTask& rhs) noexcept
{
    lhs.swap(rhs);
}
