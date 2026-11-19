#pragma once

#include <cstddef>
#include <vector>

// Клас InterpolationTask інкапсулює набір вузлів інтерполяції (xs, ys)
// та контролює власні інваріанти:
//   - xs.size() == ys.size() && xs.size() >= 2;
//   - жодне значення xs/ys не є NaN/Inf;
//   - усі абсциси (xs) унікальні та відсортовані за зростанням.
// Об'єкт, що не задовольняє ці умови, не може бути створений і не може
// перебувати в некоректному стані, доступному через публічний інтерфейс.
class InterpolationTask
{
public:
    // Гарантія: strong. Якщо конструктор кидає виняток, об'єкт не
    // створюється (конструктори завжди надають strong-гарантію за
    // визначенням мови).
    InterpolationTask(std::vector<double> xs, std::vector<double> ys);

    // Гарантія: strong. У разі винятку стан *this залишається
    // попереднім (копіювання+перевірка нового набору виконується до
    // будь-якої модифікації існуючих даних, після чого відбувається
    // обмін (swap), який сам по собі не кидає винятків).
    void replaceNodes(std::vector<double> xs, std::vector<double> ys);

    // Гарантія: strong (чисте обчислення, не змінює стан).
    // Кидає ExtrapolationNotSupportedError, якщо x поза [xs.front(), xs.back()]
    // і allowExtrapolation == false.
    double interpolateLinear(double x, bool allowExtrapolation = false) const;

    // Гарантія: strong (чисте обчислення, не змінює стан).
    double interpolateLagrange(double x) const;

    // Гарантія: nothrow.
    std::size_t nodeCount() const noexcept;

    // Гарантія: nothrow.
    const std::vector<double>& xs() const noexcept;

    // Гарантія: nothrow.
    const std::vector<double>& ys() const noexcept;

    // Гарантія: strong. Кидає std::out_of_range (стандартний тип
    // винятку), якщо index >= nodeCount().
    double nodeX(std::size_t index) const;
    double nodeY(std::size_t index) const;

    // Гарантія: nothrow. Обмін станом двох об'єктів без можливості
    // виникнення винятків - основа ідіоми copy-and-swap.
    void swap(InterpolationTask& other) noexcept;

private:
    std::vector<double> xs_;
    std::vector<double> ys_;
};

void swap(InterpolationTask& lhs, InterpolationTask& rhs) noexcept;
