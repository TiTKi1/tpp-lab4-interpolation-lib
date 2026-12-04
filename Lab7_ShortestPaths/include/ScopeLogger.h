#pragma once

#include <string>

// RAII-клас для дослідження розкручування стека (stack unwinding).
// Конструктор виводить повідомлення про вхід в область видимості,
// деструктор – про вихід із неї, зокрема під час поширення винятку.
class ScopeLogger
{
public:
    explicit ScopeLogger(std::string name);
    ~ScopeLogger() noexcept;

    ScopeLogger(const ScopeLogger&) = delete;
    ScopeLogger& operator=(const ScopeLogger&) = delete;

private:
    std::string name_;
};
