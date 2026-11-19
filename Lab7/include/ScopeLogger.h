#pragma once

#include <string>

// Допоміжний RAII-клас для дослідження розкручування стека (stack
// unwinding). Конструктор виводить повідомлення про вхід у область
// видимості, деструктор - про вихід з неї (у тому числі під час
// розкручування стека через виняток).
class ScopeLogger
{
public:
    explicit ScopeLogger(std::string label);
    ~ScopeLogger();

    ScopeLogger(const ScopeLogger&) = delete;
    ScopeLogger& operator=(const ScopeLogger&) = delete;

private:
    std::string label_;
};
