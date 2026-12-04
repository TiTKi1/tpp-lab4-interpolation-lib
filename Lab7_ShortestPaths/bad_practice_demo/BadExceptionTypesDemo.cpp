// Демонстрація некоректного підходу: генерування винятків примітивних
// типів (int, std::string) замість класів, похідних від std::exception.
//
// catch (const std::exception&) такі винятки НЕ перехоплює, оскільки int і
// std::string не належать до ієрархії std::exception. Перехопити їх можна
// лише окремими обробниками для кожного типу або універсальним catch (...),
// який не дає доступу до типу та діагностичних даних помилки.

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace
{

// Антипатерн 1: код помилки у вигляді int (наприклад, "недопустима вершина").
void findPathWithIntError(int vertex)
{
    if (vertex < 0)
    {
        throw 404;
    }
}

// Антипатерн 2: повідомлення у вигляді std::string.
void findPathWithStringError()
{
    throw std::string("Шлях між вершинами відсутній");
}

// Рекомендований підхід: стандартний клас винятку.
void findPathWithStandardError()
{
    throw std::invalid_argument("Недопустима вершина -1");
}

void demonstrate(const char* title, void (*action)())
{
    std::cout << "--- " << title << " ---\n";
    try
    {
        action();
    }
    catch (const std::exception& e)
    {
        std::cout << "catch (const std::exception&) перехопив: " << e.what() << '\n';
    }
    catch (...)
    {
        std::cout << "catch (const std::exception&) НЕ спрацював; перехоплено лише catch (...) "
                     "- тип і текст помилки недоступні\n";
    }
}

} // namespace

int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    demonstrate("throw int", [] { findPathWithIntError(-1); });
    demonstrate("throw std::string", [] { findPathWithStringError(); });
    demonstrate("throw std::invalid_argument", [] { findPathWithStandardError(); });

    std::cout << "\n--- окремий обробник для кожного примітивного типу ---\n";
    try
    {
        findPathWithStringError();
    }
    catch (int code)
    {
        std::cout << "catch (int): " << code << '\n';
    }
    catch (const std::string& message)
    {
        std::cout << "catch (const std::string&): " << message << '\n';
    }

    std::cout << "\nВисновок: винятки int/std::string обходять обробники std::exception, "
                 "тому для кожного примітивного типу потрібен окремий catch або непрозорий "
                 "catch (...). Класи, похідні від std::exception, мають єдиний інтерфейс what() "
                 "і перехоплюються через базовий клас.\n";
    return 0;
}
