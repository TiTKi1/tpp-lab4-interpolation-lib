#include "ScopeLogger.h"

#include <iostream>

ScopeLogger::ScopeLogger(std::string label)
    : label_(std::move(label))
{
    std::cout << "[ScopeLogger] enter: " << label_ << '\n';
}

ScopeLogger::~ScopeLogger()
{
    // Деструктор не повинен поширювати винятки (noexcept за замовчуванням).
    std::cout << "[ScopeLogger] exit:  " << label_ << '\n';
}
