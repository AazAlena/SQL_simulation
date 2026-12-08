# SQL-подобные запросы к CSV-файлам (sqlsim)

Консольная утилита, которая принимает SQL-подобный запрос (например,
`SELECT name, score FROM students.csv WHERE grade = 5 LIMIT 10`), читает данные
из CSV-файла и выводит результирующую таблицу.

> Текущая версия реализует базовый набор операций: чтение CSV, `SELECT` с
> выбором колонок, фильтрацию `WHERE` (включая `AND`/`OR`), ограничение `LIMIT`.

## Структура проекта

```
SQL_simulation/
├── CMakeLists.txt              # сборка, тесты и упаковка (CMake >= 3.10, C++17)
├── include/
│   └── sqlsim/
│       ├── csv.h               # классы Table и CsvReader
│       └── sql.h               # SelectQuery, SqlEngine, вспомогательные функции
├── src/
│   ├── main.cpp                # главный цикл REPL
│   ├── csv.cpp                 # чтение и печать CSV
│   └── sql.cpp                 # разбор и выполнение команд
├── tests/
│   ├── cli_tests.py            # CLI-тесты (запускаются через ctest)
│   └── data/
│       └── students.csv        # тестовые данные
└── .github/workflows/          # CI (push) и Release (теги v*)
```

## Быстрый старт

```bash
cmake -S . -B build
cmake --build build
./build/sqlsim
```

Программа запускает интерактивный цикл с приглашением `SQL>`. Введите запрос,
например `SELECT name, score FROM tests/data/students.csv WHERE grade = 5`.
Для выхода — `exit` (или `quit`), либо Ctrl+D (конец ввода).

## Тесты

```bash
ctest --test-dir build --output-on-failure
```

Тесты также запускаются автоматически в GitHub Actions при каждом пуше
(см. `.github/workflows/ci.yml`).

## Поддерживаемый синтаксис

```
SELECT * | колонка1, колонка2, ... FROM файл.csv
       [WHERE условие [AND|OR условие ...]] [LIMIT n]
```

- `SELECT *` — все колонки, либо явный список имён через запятую.
- `WHERE колонка оператор значение` — фильтрация строк. Операторы:
  `=`, `!=`, `<`, `>`, `<=`, `>=`. Числа сравниваются как числа, остальное — как строки.
- Несколько условий объединяются через `AND` и `OR`; приоритет `AND` выше `OR`
  (как в SQL). Скобок нет.
- `LIMIT n` — первые `n` строк результата (`n` — неотрицательное целое).
- Ключевые слова регистронезависимы (`select` = `SELECT`).
- Имя после `FROM` — путь к CSV-файлу относительно рабочего каталога.

## Примеры

Тестовые данные `tests/data/students.csv`:

```
name,grade,score,enrolled
Alice,5,4.5,2026-01-15
Bob,4,3.8,2026-02-20
Carol,5,4.9,2026-03-05
David,3,3.2,2026-01-08
Eva,4,4.0,2026-02-14
Frank,2,2.7,2026-03-21
Grace,5,4.85,2026-01-30
Henry,1,2.0,2026-04-02
Ivy,4,3.95,2026-02-05
Jack,3,3.5,2026-03-18
"Kim, Jr.",5,4.75,2026-01-22
Liam,2,2.9,2026-04-11
Mia,4,4.25,2026-02-27
Noah,3,3.6,2026-03-09
Olivia,5,4.95,2026-01-03
```

```sql
SELECT * FROM tests/data/students.csv
SELECT name, score FROM tests/data/students.csv
SELECT name FROM tests/data/students.csv WHERE grade = 5
SELECT name FROM tests/data/students.csv WHERE score > 4 LIMIT 1
SELECT name FROM tests/data/students.csv WHERE grade = 5 AND score > 4
SELECT name FROM tests/data/students.csv WHERE grade = 4 OR score > 4.8
SELECT name FROM tests/data/students.csv WHERE grade = 4 OR grade = 5 AND score > 4.8
```

В последнем примере `AND` имеет приоритет выше `OR`, поэтому условие читается как
`grade = 4 OR (grade = 5 AND score > 4.8)`.

## Формат CSV

Первая строка файла — заголовок (имена колонок), остальные строки — данные.
Парсер учитывает кавычки: запятая внутри кавычек не разделяет поля, а `""`
внутри кавычек означает литеральную кавычку.

## Дистрибутив

```bash
cpack --config build/CPackConfig.cmake -B dist
```

Готовый архив появится в `dist/`. При пуше тега `v*` GitHub Actions собирает
дистрибутивы для Linux и Windows и публикует их в GitHub Release.

## Ограничения

- В `WHERE` нет скобок: приоритет фиксирован (`AND` выше `OR`).
- Значение в условии не должно содержать пробелов.
- `AND`/`OR` нельзя использовать как имя колонки или значение.
- Нет `ORDER BY`, `GROUP BY`, `JOIN`, `INSERT`/`UPDATE`/`DELETE`.

## Сторонние библиотеки

Не используются — проект собирается только стандартной библиотекой C++17.
