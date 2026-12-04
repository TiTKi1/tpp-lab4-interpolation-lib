# Лабораторна робота №7. Обробка виключень. Тестування програми

**Варіант 10 — «Найкоротші шляхи».** Статична бібліотека пошуку найкоротших
шляхів (алгоритм Дейкстри, алгоритм Флойда–Воршелла, відновлення маршруту),
модернізована механізмами обробки винятків, гарантіями безпеки щодо винятків
та модульними тестами Google Test.

## Структура проєкту

```
Lab7_ShortestPaths/
├── include/
│   ├── GraphExceptions.h     – ієрархія користувацьких винятків
│   ├── WeightedGraph.h       – клас зі станом та інваріантами
│   ├── ShortestPaths.h       – алгоритми (Дейкстра, Флойд–Воршелл, маршрут)
│   └── ScopeLogger.h         – RAII-клас для дослідження stack unwinding
├── src/                      – реалізація бібліотеки ShortestPathsLib
├── demo/main.cpp             – демонстраційна програма ShortestPathsDemo
├── bad_practice_demo/
│   └── BadExceptionTypesDemo.cpp – throw int / throw std::string
├── tests/ShortestPathsTests.cpp  – модульні тести Google Test
├── CMakeLists.txt, CMakePresets.json, vcpkg.json
```

| Ціль CMake | Тип | Призначення |
|---|---|---|
| `ShortestPathsLib` | STATIC | бібліотека: `WeightedGraph`, алгоритми, винятки, `ScopeLogger` |
| `ShortestPathsDemo` | exe | демонстрація обробки помилкових ситуацій |
| `BadExceptionTypesDemo` | exe | демонстрація некоректних типів винятків |
| `ShortestPathsTests` | exe | модульні тести (CTest через `gtest_discover_tests`) |

## Збирання та запуск

Потрібні Visual Studio 2026 (MSVC, C++20), CMake ≥ 3.21 і vcpkg
(змінна середовища `VCPKG_ROOT`; залежність `gtest` встановлюється
автоматично в режимі manifest).

```powershell
cmake --preset default
cmake --build --preset debug
ctest --preset debug
.\build\Debug\ShortestPathsDemo.exe
.\build\Debug\BadExceptionTypesDemo.exe
.\build\Debug\ShortestPathsTests.exe
```

## 1. Інваріанти класу `WeightedGraph`

1. `1 <= vertexCount() <= kMaxVertices` (`kMaxVertices = 2000` — обмеження
   ресурсів, бо матриця Флойда–Воршелла має розмір V²);
2. для кожного ребра `from < vertexCount()` і `to < vertexCount()`;
3. вага ребра не дорівнює зарезервованим значенням `kInfinity`
   (позначка недосяжності) та `numeric_limits<long long>::min()`.

Усі перевірки виконуються **до** зміни полів. Конструктор із недопустимою
кількістю вершин генерує виняток і об'єкт не створюється; `addEdge()` і
`replaceEdges()` перевіряють ребра до фіксації. Поля закриті, `edges()`
повертає константне посилання, тому некоректний стан недоступний через
публічний інтерфейс.

## 2. Ієрархія винятків і сценарії помилок

```
std::runtime_error
└── GraphError
    ├── InvalidVertexError   – parameter(), vertex(), vertexCount()
    ├── NegativeWeightError  – from(), to(), weight()
    ├── PathNotFoundError    – source(), target()
    └── NegativeCycleError   – vertex()
```

| № | Операція | Умова | Тип винятку |
|---|---|---|---|
| 1 | `dijkstra`, `addEdge`, `replaceEdges`, `findShortestRoute` | вершина поза `[0, V)` | `InvalidVertexError` |
| 2 | `dijkstra` | ребро з від'ємною вагою | `NegativeWeightError` |
| 3 | `reconstructPath`, `findShortestRoute` | цільова вершина недосяжна | `PathNotFoundError` |
| 4 | `reconstructPath` | `target` або значення `previous[]` поза межами | `std::out_of_range` |
| 5 | `dijkstra`, `floydWarshall` | сума довжин виходить за діапазон `long long` | `std::overflow_error` |
| + | `floydWarshall` | цикл від'ємної ваги | `NegativeCycleError` |
| + | конструктор, `addEdge` | 0 або > 2000 вершин; зарезервована вага | `std::invalid_argument` |
| + | `averageShortestPathLength` | немає жодної досяжної пари | `std::domain_error` |

`isReachable()` для коректного індексу повертає `bool` і не генерує виняток:
відсутність шляху для неї — звичайний результат, а не помилка.

## 3. Ланцюжок поширення винятку

`findShortestRoute()` (верхній рівень, не перехоплює) → `computeRoute()`
(проміжний: `catch (const GraphError&)` / `catch (const std::exception&)`,
діагностика в `std::cerr`, **`throw;`**) → `dijkstra()` / `reconstructPath()` /
`validateVertex()` (нижній рівень — виникнення винятку). Оскільки
використано `throw;`, а не `throw error;`, у `main()` виняток перехоплюється
за початковим типом (`PathNotFoundError`), без зрізання.

## 4. Гарантії безпеки

| Метод | Гарантія |
|---|---|
| `WeightedGraph(n, directed)` | strong (об'єкт не створюється) |
| `addEdge()` | strong (перевірка → `push_back` тривіального `Edge`) |
| `replaceEdges()` | **strong**, prepare-then-commit: тимчасовий вектор + `swap()` |
| `validateVertex()` | strong (не змінює стан) |
| `vertexCount()`, `edgeCount()`, `isDirected()`, `edges()`, `hasNegativeWeights()`, `swap()` | no-throw (`noexcept`) |
| `~ScopeLogger()` | no-throw (`noexcept`, винятки виведення поглинаються) |
| `dijkstra`, `floydWarshall`, `reconstructPath`, `findShortestRoute` | strong (граф передається `const&`, результат будується в локальних об'єктах) |

## 5. Розкручування стека (`ScopeLogger`)

`levelOne()` → `levelTwo()` (перехоплює `GraphError`, `throw;`) →
`levelThree()` (викликає `dijkstra` для графа з від'ємною вагою).
У кожній функції на вході створюється `ScopeLogger`.

**Очікувана послідовність (записана до запуску програми):**

```
[ENTER] levelOne
[ENTER] levelTwo
[ENTER] levelThree
levelThree: виклик dijkstra для графа з від'ємною вагою
[EXIT ] levelThree        <- деструктор до входу в catch levelTwo
[LOG] levelTwo перехопив: ... -> throw;
[EXIT ] levelTwo
[EXIT ] levelOne          <- рядок після levelTwo() у levelOne не виконується
[MAIN] перехоплено NegativeWeightError (тип збережено після throw;) ...
Програма продовжує роботу
```

**Фактичний результат `ShortestPathsDemo.exe`:**

```
[ENTER] levelOne
[ENTER] levelTwo
[ENTER] levelThree
levelThree: виклик dijkstra для графа з від'ємною вагою
[EXIT ] levelThree
[LOG] levelTwo перехопив: Від'ємна вага ребра 1 -> 2 (w = -5) недопустима для алгоритму Дейкстри -> throw;
[EXIT ] levelTwo
[EXIT ] levelOne
[MAIN] перехоплено NegativeWeightError (тип збережено після throw;): ребро 1->2, w=-5
Програма продовжує роботу
```

**Порівняння:** фактична послідовність збіглася з очікуваною. Деструктор
`ScopeLogger` у `levelThree` викликається до входу в обробник `levelTwo`
(розкручування стека завершує область видимості функції, де виник виняток);
після `throw;` знищуються логери `levelTwo` і `levelOne` — у порядку,
зворотному до створення (LIFO). Рядки після викликів, що завершилися
винятком, не виконуються. Тип `NegativeWeightError` зберігся після
повторного генерування.

## 6. Некоректні типи винятків (`BadExceptionTypesDemo`)

`throw 404;` і `throw std::string(...)` не перехоплюються обробником
`catch (const std::exception&)` — лише окремими `catch (int)` /
`catch (const std::string&)` або універсальним `catch (...)`, який не дає
доступу до типу та тексту помилки. `std::invalid_argument` перехоплюється
через базовий клас.

**Висновок:** у бібліотеках слід генерувати стандартні винятки або власні
класи, похідні від `std::exception`: вони мають єдиний інтерфейс `what()`,
утворюють ієрархію (можна обробити загально через базовий клас або
спеціалізовано через похідний) і можуть нести структуровані діагностичні
дані. Примітивні типи обходять звичайні обробники і змушують писати
окремий `catch` для кожного типу.

## 7. Модульні тести

31 тест у 6 наборах (`WeightedGraphTest`, `ShortestPathsTest`, `BoundaryTest`,
`ErrorTest`, `InvariantTest`, `StrongGuaranteeTest`), усі пройдені:
`ctest --preset debug` → `100% tests passed out of 31`.

- правильність алгоритмів (Дейкстра, Флойд–Воршелл, відновлення маршруту),
  `EXPECT_NEAR` для `averageShortestPathLength()`;
- `EXPECT_THROW` для кожного сценарію помилки, включно з перевіркою, що
  тип зберігається після `throw;` у ланцюжку викликів;
- граничні значення: 1 і 2000 вершин, остання допустима вершина, нульові ваги,
  найбільша довжина шляху без переповнення (`kInfinity - 1`);
- інваріанти та strong-гарантія (повне порівняння набору ребер до і після
  невдалої операції);
- `static_assert` для `noexcept`-методів.

### Негативний самоконтроль

У `WeightedGraph::replaceEdges()` тимчасово замінено prepare-then-commit на
поступову зміну стану:

```cpp
edges_.clear();
for (const Edge& edge : newEdges)
{
    validateEdge(edge);
    edges_.push_back(edge);
}
```

Результат: `[  FAILED  ] 2 tests` —
`StrongGuaranteeTest.FailedReplaceEdgesKeepsAllEdges` (після винятку
залишилося 2 ребра замість 3) та
`StrongGuaranteeTest.ReservedWeightInBatchKeepsAllEdges`
(`{ 1->2(2) }` замість `{ 0->1(1) }`). Тест інваріантів при цьому пройшов:
некоректна реалізація зберігає базову гарантію, але порушує сильну.
Після відновлення правильної реалізації всі 31 тест знову пройдені.

## Висновки

Стандартні винятки (`std::invalid_argument`, `std::out_of_range`,
`std::overflow_error`, `std::domain_error`) використано там, де категорія
помилки збігається з усталеною семантикою стандартної бібліотеки; власні
класи `GraphError` — для помилок предметної області, які потребують
діагностичних даних (вершина, ребро, вага, пара вершин). Інваріанти
`WeightedGraph` зберігаються завдяки перевірці до зміни стану, сильна
гарантія `replaceEdges()` — завдяки prepare-then-commit, RAII та
розкручування стека гарантують звільнення ресурсів, а модульні тести
(разом із негативним самоконтролем) підтверджують коректність реалізації.
