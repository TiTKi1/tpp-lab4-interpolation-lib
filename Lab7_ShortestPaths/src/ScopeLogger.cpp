#include "ScopeLogger.h"

#include <iostream>
#include <utility>

ScopeLogger::ScopeLogger(std::string name)
    : name_(std::move(name))
{
    std::cout << "[ENTER] " << name_ << '\n';
}

ScopeLogger::~ScopeLogger() noexcept
{
    // Деструктор не допускає поширення винятків: будь-яка помилка
    // виведення поглинається всередині.
    try
    {
        std::cout << "[EXIT ] " << name_ << '\n';
    }
    catch (...)
    {
    }
}
