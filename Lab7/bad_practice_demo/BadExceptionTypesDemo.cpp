// Демонстрація некоректного підходу до генерування винятків:
// використання примітивних типів (int, std::string) замість класів
// винятків, похідних від std::exception.
//
// Висновок (дублюється в README.md): catch(const std::exception&) НЕ
// перехоплює виняток, кинутий як int або std::string, оскільки ці
// типи не успадковані від std::exception. Такий виняток перехоплює
// лише catch(...), яка не дає жодної типобезпечної інформації про
// причину помилки. Тому варто завжди використовувати стандартні або
// власні класи винятків, похідні від std::exception, а не примітивні
// типи.

#include <iostream>
#include <string>

namespace
{
void throwPrimitiveInt()
{
    throw 42;
}

void throwPrimitiveString()
{
    throw std::string("помилка у вигляді std::string");
}

void demonstrate(const char* label, void (*thrower)())
{
    std::cout << "--- " << label << " ---\n";
    try
    {
        thrower();
    }
    catch (const std::exception& e)
    {
        // Цей блок НІКОЛИ не виконається для throw int / throw std::string,
        // оскільки жоден з цих типів не є std::exception.
        std::cout << "catch(const std::exception&) перехопив: " << e.what() << '\n';
    }
    catch (...)
    {
        std::cout << "catch(...) перехопив виняток невідомого типу "
                     "(catch(const std::exception&) його НЕ побачив)\n";
    }
}
} // namespace

int main()
{
    demonstrate("throw int", &throwPrimitiveInt);
    demonstrate("throw std::string", &throwPrimitiveString);

    std::cout << "\nВисновок: catch(const std::exception&) не перехоплює "
                 "винятки примітивних типів (int, std::string); це "
                 "перехоплює лише catch(...), без типобезпечної "
                 "діагностики. Використовуйте класи, похідні від "
                 "std::exception, а не примітивні типи.\n";
    return 0;
}
