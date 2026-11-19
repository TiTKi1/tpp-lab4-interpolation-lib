#include "InterpolationExceptions.h"
#include "InterpolationTask.h"
#include "ScopeLogger.h"

#include <iostream>
#include <limits>
#include <vector>

namespace
{

// --- Демонстрація розкручування стека (stack unwinding) ---------------
// Три вкладені рівні викликів, кожен створює власний ScopeLogger.
// На найглибшому рівні навмисно кидається виняток, щоб спостерігати
// порядок знищення об'єктів ScopeLogger під час розкручування стека.

void levelThree()
{
    ScopeLogger logger("levelThree");
    std::cout << "[levelThree] генеруємо EmptyNodeSetError\n";
    throw EmptyNodeSetError();
}

void levelTwo()
{
    ScopeLogger logger("levelTwo");
    levelThree();
}

void levelOne()
{
    ScopeLogger logger("levelOne");
    levelTwo();
}

void demonstrateStackUnwinding()
{
    std::cout << "\n=== Демонстрація розкручування стека (RAII/ScopeLogger) ===\n";
    std::cout << "Очікувана послідовність повідомлень (документовано в README.md):\n"
                 "  enter levelOne -> enter levelTwo -> enter levelThree ->\n"
                 "  [levelThree] генеруємо EmptyNodeSetError ->\n"
                 "  exit levelThree -> exit levelTwo -> exit levelOne ->\n"
                 "  перехоплено у demonstrateStackUnwinding\n\n";
    try
    {
        levelOne();
    }
    catch (const EmptyNodeSetError& error)
    {
        std::cout << "Перехоплено у demonstrateStackUnwinding: " << error.what() << '\n';
    }
}

// --- Демонстрація звичайного використання та ланцюжка винятків --------

void demonstrateBasicUsage()
{
    std::cout << "\n=== Базове використання InterpolationTask ===\n";
    InterpolationTask task({0.0, 1.0, 2.0, 3.0}, {0.0, 1.0, 4.0, 9.0});

    std::cout << "Кількість вузлів: " << task.nodeCount() << '\n';
    std::cout << "Лінійна інтерполяція у x=1.5: " << task.interpolateLinear(1.5) << '\n';
    std::cout << "Лагранж (квадратична) у x=1.5: " << task.interpolateLagrange(1.5) << '\n';

    try
    {
        task.interpolateLinear(10.0); // поза межами, екстраполяція заборонена за замовчуванням
    }
    catch (const ExtrapolationNotSupportedError& error)
    {
        std::cout << "Очікувано перехоплено: " << error.what() << '\n';
    }

    try
    {
        task.nodeX(100); // вихід за індекс -> std::out_of_range (стандартний тип)
    }
    catch (const std::out_of_range& error)
    {
        std::cout << "Очікувано перехоплено std::out_of_range: " << error.what() << '\n';
    }
}

void demonstrateErrorScenarios()
{
    std::cout << "\n=== Демонстрація сценаріїв помилок (варіант 3: Інтерполяція) ===\n";

    auto report = [](const char* label, auto&& action)
    {
        try
        {
            action();
            std::cout << label << ": виняток НЕ було кинуто (несподівано)\n";
        }
        // Обробники розташовані від найбільш спеціалізованого типу до
        // загального.
        catch (const EmptyNodeSetError& e)
        {
            std::cout << label << ": EmptyNodeSetError - " << e.what() << '\n';
        }
        catch (const InvalidNodeCountError& e)
        {
            std::cout << label << ": InvalidNodeCountError - " << e.what() << '\n';
        }
        catch (const DuplicateAbscissaError& e)
        {
            std::cout << label << ": DuplicateAbscissaError - " << e.what() << '\n';
        }
        catch (const NonFiniteValueError& e)
        {
            std::cout << label << ": NonFiniteValueError - " << e.what() << '\n';
        }
        catch (const InterpolationError& e)
        {
            std::cout << label << ": InterpolationError (базовий) - " << e.what() << '\n';
        }
        catch (const std::exception& e)
        {
            std::cout << label << ": std::exception - " << e.what() << '\n';
        }
    };

    report("Порожній набір", []
    {
        InterpolationTask task({}, {});
        (void)task;
    });

    report("Невідповідна кількість", []
    {
        InterpolationTask task({1.0}, {1.0});
        (void)task;
    });

    report("Дублікат абсциси", []
    {
        InterpolationTask task({1.0, 2.0, 2.0}, {1.0, 4.0, 5.0});
        (void)task;
    });

    report("NaN серед значень", []
    {
        InterpolationTask task({1.0, 2.0, 3.0}, {1.0, std::numeric_limits<double>::quiet_NaN(), 3.0});
        (void)task;
    });
}

void demonstrateStrongGuarantee()
{
    std::cout << "\n=== Демонстрація strong-гарантії для replaceNodes ===\n";
    InterpolationTask task({0.0, 1.0, 2.0}, {0.0, 2.0, 4.0});

    std::cout << "До спроби заміни: вузлів=" << task.nodeCount()
               << ", xs[0]=" << task.nodeX(0) << '\n';

    try
    {
        // Другий набір навмисно некоректний (дублікат абсциси) - заміна
        // має бути повністю відхилена, стан task не повинен змінитися.
        task.replaceNodes({5.0, 5.0, 6.0}, {1.0, 2.0, 3.0});
    }
    catch (const InterpolationError& error)
    {
        std::cout << "Заміну відхилено: " << error.what() << '\n';
    }

    std::cout << "Після невдалої спроби: вузлів=" << task.nodeCount()
               << ", xs[0]=" << task.nodeX(0)
               << " (стан не змінився - strong-гарантія дотримана)\n";

    task.replaceNodes({10.0, 20.0, 30.0}, {100.0, 200.0, 300.0});
    std::cout << "Після успішної заміни: вузлів=" << task.nodeCount()
               << ", xs[0]=" << task.nodeX(0) << '\n';
}

} // namespace

int main()
{
    demonstrateBasicUsage();
    demonstrateErrorScenarios();
    demonstrateStrongGuarantee();
    demonstrateStackUnwinding();
    return 0;
}
