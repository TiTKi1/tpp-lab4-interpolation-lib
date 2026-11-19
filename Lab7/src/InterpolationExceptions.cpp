#include "InterpolationExceptions.h"

#include <sstream>

namespace
{
std::string formatInvalidNodeCount(std::size_t xsCount, std::size_t ysCount, std::size_t required)
{
    std::ostringstream oss;
    oss << "Некоректна кількість вузлів: xs.size()=" << xsCount
        << ", ys.size()=" << ysCount << ", потрібно щонайменше " << required;
    return oss.str();
}

std::string formatDuplicateAbscissa(double value, std::size_t firstIndex, std::size_t secondIndex)
{
    std::ostringstream oss;
    oss << "Дублікат абсциси x=" << value << " на позиціях " << firstIndex
        << " та " << secondIndex;
    return oss.str();
}

std::string formatNonFiniteValue(const std::string& arrayName, std::size_t index, double value)
{
    std::ostringstream oss;
    oss << "Нескінченне або невизначене значення у масиві " << arrayName
        << "[" << index << "] = " << value;
    return oss.str();
}

std::string formatExtrapolation(double requestedX, double minX, double maxX)
{
    std::ostringstream oss;
    oss << "Точка x=" << requestedX << " виходить за межі [" << minX << ", " << maxX
        << "], а операція не підтримує екстраполяцію";
    return oss.str();
}
} // namespace

InterpolationError::InterpolationError(const std::string& message)
    : std::runtime_error(message)
{
}

EmptyNodeSetError::EmptyNodeSetError()
    : InterpolationError("Набір вузлів порожній")
{
}

InvalidNodeCountError::InvalidNodeCountError(std::size_t xsCount, std::size_t ysCount, std::size_t required)
    : InterpolationError(formatInvalidNodeCount(xsCount, ysCount, required))
    , xsCount_(xsCount)
    , ysCount_(ysCount)
    , required_(required)
{
}

DuplicateAbscissaError::DuplicateAbscissaError(double value, std::size_t firstIndex, std::size_t secondIndex)
    : InterpolationError(formatDuplicateAbscissa(value, firstIndex, secondIndex))
    , value_(value)
    , firstIndex_(firstIndex)
    , secondIndex_(secondIndex)
{
}

NonFiniteValueError::NonFiniteValueError(const std::string& arrayName, std::size_t index, double value)
    : InterpolationError(formatNonFiniteValue(arrayName, index, value))
    , arrayName_(arrayName)
    , index_(index)
    , value_(value)
{
}

ExtrapolationNotSupportedError::ExtrapolationNotSupportedError(double requestedX, double minX, double maxX)
    : InterpolationError(formatExtrapolation(requestedX, minX, maxX))
    , requestedX_(requestedX)
    , minX_(minX)
    , maxX_(maxX)
{
}
