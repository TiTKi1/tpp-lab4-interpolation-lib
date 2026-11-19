#pragma once

#include <stdexcept>
#include <string>

// Ієрархія користувацьких винятків бібліотеки InterpolationLib.
// Базовий клас успадкований від std::runtime_error; усі похідні класи
// додають діагностичну інформацію про конкретний сценарій помилки.

class InterpolationError : public std::runtime_error
{
public:
    explicit InterpolationError(const std::string& message);
};

// Сценарій 1: порожній набір вузлів (xs/ys не містять жодної точки).
class EmptyNodeSetError : public InterpolationError
{
public:
    EmptyNodeSetError();
};

// Сценарій 2: кількість абсцис і ординат не збігається, або кількість
// вузлів недостатня для запитаної операції.
class InvalidNodeCountError : public InterpolationError
{
public:
    InvalidNodeCountError(std::size_t xsCount, std::size_t ysCount, std::size_t required);

    std::size_t xsCount() const noexcept { return xsCount_; }
    std::size_t ysCount() const noexcept { return ysCount_; }
    std::size_t required() const noexcept { return required_; }

private:
    std::size_t xsCount_;
    std::size_t ysCount_;
    std::size_t required_;
};

// Сценарій 3: серед абсцис знайдено дублікат (дві однакові координати x).
class DuplicateAbscissaError : public InterpolationError
{
public:
    DuplicateAbscissaError(double value, std::size_t firstIndex, std::size_t secondIndex);

    double value() const noexcept { return value_; }
    std::size_t firstIndex() const noexcept { return firstIndex_; }
    std::size_t secondIndex() const noexcept { return secondIndex_; }

private:
    double value_;
    std::size_t firstIndex_;
    std::size_t secondIndex_;
};

// Сценарій 4: серед вузлів (xs або ys) знайдено NaN або Inf.
class NonFiniteValueError : public InterpolationError
{
public:
    NonFiniteValueError(const std::string& arrayName, std::size_t index, double value);

    const std::string& arrayName() const noexcept { return arrayName_; }
    std::size_t index() const noexcept { return index_; }
    double value() const noexcept { return value_; }

private:
    std::string arrayName_;
    std::size_t index_;
    double value_;
};

// Сценарій 5: запит інтерполяції у точці поза [xs.front(), xs.back()],
// якщо операція не підтримує екстраполяцію.
class ExtrapolationNotSupportedError : public InterpolationError
{
public:
    ExtrapolationNotSupportedError(double requestedX, double minX, double maxX);

    double requestedX() const noexcept { return requestedX_; }
    double minX() const noexcept { return minX_; }
    double maxX() const noexcept { return maxX_; }

private:
    double requestedX_;
    double minX_;
    double maxX_;
};
