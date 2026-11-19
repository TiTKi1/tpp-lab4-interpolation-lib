# Лабораторна робота №7. Обробка винятків. Тестування програми

**Варіант 3 (Інтерполяція)** — модернізація бібліотеки `InterpolationLib`
з лабораторної роботи №4 (`StudentA_InterpolationLib`): клас
`InterpolationTask`, ієрархія винятків, RAII, strong-гарантія безпеки та
модульні тести Google Test.

## Структура проєкту

```
Lab7/
├── include/
│   ├── InterpolationTask.h        – клас із набором вузлів інтерполяції
│   ├── InterpolationExceptions.h  – ієрархія користувацьких винятків
│   └── ScopeLogger.h              – RAII-клас для дослідження stack unwinding
├── src/
│   ├── InterpolationTask.cpp
│   ├── InterpolationExceptions.cpp
│   ├── ScopeLogger.cpp
│   └── main.cpp                   – демонстраційна програма (InterpolationDemo)
├── bad_practice_demo/
│   └── BadExceptionTypesDemo.cpp  – демонстрація throw int / throw std::string
├── tests/
│   └── InterpolationTaskTests.cpp – 18 тестів Google Test
├── CMakeLists.txt
├── CMakePresets.json
└── vcpkg.json
```

## 1. Інваріанти об'єкта `InterpolationTask`

- `xs.size() == ys.size()` і `xs.size() >= 2`;
- жодне значення `xs`/`ys` не є NaN/Inf;
- усі абсциси унікальні та відсортовані за зростанням.

Об'єкт, що не задовольняє ці умови, **не може бути створений**: порушення
виявляються до будь-якого присвоєння полям `xs_`/`ys_`, тому некоректний
стан ніколи не стає доступним через публічний інтерфейс. Конструктор і
`replaceNodes()` або повністю успішні, або не змінюють `*this` взагалі.

## 2. Ієрархія винятків

```
std::runtime_error
└── InterpolationError
    ├── EmptyNodeSetError            – порожній набір вузлів
    ├── InvalidNodeCountError        – xs.size() != ys.size() або < 2
    ├── DuplicateAbscissaError       – дублікат абсциси x
    ├── NonFiniteValueError          – NaN/Inf серед xs/ys
    └── ExtrapolationNotSupportedError – x поза [xmin, xmax], екстраполяція заборонена
```

Базовий клас `InterpolationError` успадкований від `std::runtime_error`.
Кожен похідний клас додає власні діагностичні дані (індекси, значення,
межі) через окремі геттери.

Стандартний тип винятку, передбачений завданням окремо від
індивідуального варіанта: `std::out_of_range`, який кидає
`std::vector::at()` у методах `InterpolationTask::nodeX()` /
`nodeY()` при виході за межі індексу.

## 3. Ланцюжок поширення винятку (3 рівні)

1. **`validateNodes()`** (найнижчий рівень) — чиста перевірка вхідних
   даних, кидає конкретний виняток одразу після виявлення проблеми.
2. **`prepareNodeSet()`** (проміжний рівень) — викликає `validateNodes()`
   у `try`, перехоплює `const InterpolationError&`, виводить
   діагностичне повідомлення в `std::cerr` і **повторно кидає той самий
   виняток через `throw;`** (без зрізання типу).
3. **`InterpolationTask::InterpolationTask()` / `replaceNodes()`**
   (найвищий рівень) — викликає `prepareNodeSet()` і **не перехоплює**
   виняток, даючи йому поширитися до коду, що створює/оновлює об'єкт.

## 4. Дослідження розкручування стека (RAII, `ScopeLogger`)

Три вкладені функції `levelOne → levelTwo → levelThree`, кожна створює
`ScopeLogger` на вході. `levelThree` кидає `EmptyNodeSetError`.

**Очікувана послідовність** (записана в код/README до запуску):
```
enter levelOne → enter levelTwo → enter levelThree →
[levelThree] генеруємо EmptyNodeSetError →
exit levelThree → exit levelTwo → exit levelOne →
перехоплено у demonstrateStackUnwinding
```

**Фактичний результат виконання `InterpolationDemo.exe`:**
```
[ScopeLogger] enter: levelOne
[ScopeLogger] enter: levelTwo
[ScopeLogger] enter: levelThree
[levelThree] генеруємо EmptyNodeSetError
[ScopeLogger] exit:  levelThree
[ScopeLogger] exit:  levelTwo
[ScopeLogger] exit:  levelOne
Перехоплено у demonstrateStackUnwinding: Набір вузлів порожній
```

Очікування повністю підтверджено: деструктори `ScopeLogger` викликаються
у порядку, **зворотному** до конструкторів (LIFO), незалежно від того, що
вихід із функцій стався через виняток, а не через звичайний `return`.

## 5. Strong-гарантія безпеки (`replaceNodes`)

Реалізована за ідіомою **copy-and-swap**: усередині `replaceNodes()`
спочатку повністю будується й перевіряється тимчасовий об'єкт
`InterpolationTask replacement(...)` із нових даних. Якщо на цьому етапі
виникає виняток, жодне поле поточного об'єкта ще не було торкнуте. Лише
після успішної побудови виконується `swap()`, який сам по собі
**не кидає винятків** (`noexcept`).

Кожен метод, що змінює стан, задокументований коментарем з гарантією:

| Метод | Гарантія |
|---|---|
| Конструктор | strong (за визначенням мови) |
| `replaceNodes()` | strong (copy-and-swap) |
| `interpolateLinear()`, `interpolateLagrange()` | strong (чисте обчислення) |
| `nodeCount()`, `xs()`, `ys()` | nothrow |
| `nodeX()`, `nodeY()` | strong (кидає `std::out_of_range`) |
| `swap()` | nothrow |

Демонстрація (`InterpolationDemo.exe`):
```
До спроби заміни: вузлів=3, xs[0]=0
Заміну відхилено: Дублікат абсциси x=5 на позиціях 0 та 1
Після невдалої спроби: вузлів=3, xs[0]=0 (стан не змінився - strong-гарантія дотримана)
Після успішної заміни: вузлів=3, xs[0]=10
```

## 6. Некоректний підхід до генерування винятків (`BadExceptionTypesDemo`)

Файл `bad_practice_demo/BadExceptionTypesDemo.cpp` кидає `int` та
`std::string` і показує, що `catch (const std::exception&)` їх **не**
перехоплює (оскільки жоден з цих типів не похідний від `std::exception`);
перехопити їх вдається лише `catch (...)`, без будь-якої типобезпечної
діагностики.

**Висновок:** завжди слід використовувати стандартні або власні класи
винятків, похідні від `std::exception`, а не примітивні типи (`int`,
`std::string` тощо) — інакше обробники, написані для «нормальних»
винятків, мовчки пропускають помилку, і єдиним способом її перехопити
залишається непрозорий `catch (...)`.

## 7. Модульні тести (Google Test, vcpkg)

18 тестів у 4 тестових наборах, **усі пройдені**:

- **`InterpolationTask`** (6) — коректні обчислення (лінійна та
  лагранжева інтерполяція, `EXPECT_NEAR`), сортування вузлів, граничні
  значення, дозволена екстраполяція.
- **`InterpolationTaskErrors`** (8) — `EXPECT_THROW` для кожного з 5
  сценаріїв помилок варіанта (порожній набір, невідповідна кількість,
  один вузол, дублікат абсциси, NaN, Inf) + `ExtrapolationNotSupportedError`
  + `std::out_of_range` для `nodeX`/`nodeY`.
- **`InterpolationTaskInvariants`** (2) — відповідність розмірів,
  відсортованість абсцис.
- **`InterpolationTaskStrongGuarantee`** (2) — стан об'єкта не
  змінюється після невдалої `replaceNodes()`; успішна заміна оновлює стан.

Додатково двома `static_assert` перевірено на етапі компіляції, що
`nodeCount()` і `swap()` справді позначені `noexcept`.

### Негативний самоконтроль

Під час виконання роботи в `validateNodes()` було тимчасово внесено
навмисну помилку (умова перевірки NaN/Inf для `xs` замінена на
`if (false && ...)`, тобто перевірка фактично вимкнена).

Після перезбирання тестів один тест одразу впав, підтвердивши, що
набір тестів дійсно виявляє регресії:

```
[ RUN      ] InterpolationTaskErrors.NonFiniteValueThrowsOnInf
...(91): error: Expected: ... throws an exception of type NonFiniteValueError.
  Actual: it throws nothing.
[  FAILED  ] InterpolationTaskErrors.NonFiniteValueThrowsOnInf
[  PASSED  ] 1 test.
[  FAILED  ] 1 test, listed below:
[  FAILED  ] InterpolationTaskErrors.NonFiniteValueThrowsOnInf
```

Після відновлення правильної реалізації всі 18 тестів знову проходять
успішно.

## Збірка та запуск

```bash
cmake --preset default
cmake --build build --config Debug
```

```bash
./build/Debug/InterpolationDemo.exe
./build/Debug/BadExceptionTypesDemo.exe
./build/Debug/InterpolationTaskTests.exe
```

Потрібні: компілятор C++20 (MSVC), CMake, vcpkg (manifest mode,
залежність `gtest` підтягується автоматично через `vcpkg.json`).
Переконайтесь, що встановлено змінну середовища `VCPKG_ROOT`.

## Висновки

1. **Обґрунтування вибору типів винятків.** Для кожного зі специфічних
   для варіанта сценаріїв (порожній набір, невідповідна кількість,
   дублікат абсциси, NaN/Inf, заборонена екстраполяція) створено окремий
   клас винятку з власними діагностичними полями — це дає змогу коду, що
   викликає бібліотеку, розрізняти причини помилки програмно
   (`catch` за конкретним типом), а не лише за текстом повідомлення.
   Стандартний `std::out_of_range` використано там, де немає сенсу
   створювати власний тип — вихід за межі індексу вже має усталену
   семантику в стандартній бібліотеці.
2. **Збереження інваріантів.** Усі перевірки виконуються до будь-якої
   модифікації полів об'єкта (у `validateNodes`/`prepareNodeSet`, що
   працюють з локальними копіями даних), тому об'єкт `InterpolationTask`
   фізично не може опинитися в неконсистентному стані.
3. **Strong-гарантія.** Продемонстровано на `replaceNodes()` через
   copy-and-swap: невдала спроба заміни не впливає на стан об'єкта,
   що підтверджено і в демонстраційній програмі, і в модульному тесті.
4. **Розкручування стека.** Деструктори локальних об'єктів (`ScopeLogger`)
   викликаються в порядку, зворотному до їх створення, незалежно від
   причини виходу з області видимості (`return` чи виняток) — це основа
   надійності RAII і причина, чому ресурси не витікають навіть при
   виникненні винятків.
5. **Модульне тестування.** Повний набір із 18 тестів підтверджує
   коректність обчислень, усі сценарії помилок, інваріанти та
   strong-гарантію; негативний самоконтроль довів, що тести справді
   здатні виявляти регресії, а не лише "завжди проходити".
6. Винятки, RAII та автоматизоване тестування разом забезпечують
   надійність програмного забезпечення: винятки відокремлюють код
   обробки помилок від основної логіки, RAII гарантує коректне
   звільнення ресурсів навіть під час розкручування стека, а модульні
   тести автоматично підтверджують, що ці механізми продовжують
   працювати правильно після будь-яких змін коду.
