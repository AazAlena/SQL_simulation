# SQL-подобные запросы к CSV-файлам (sqlsim)

Консольная утилита, которая принимает SQL-подобный запрос (например,
`SELECT name, score FROM students.csv WHERE grade = 5 LIMIT 10`), читает данные
из CSV-файла и выводит результирующую таблицу.

> Текущая версия реализует базовый набор операций: чтение CSV, `SELECT` с
> выбором колонок, фильтрацию `WHERE` (включая `AND`/`OR`), ограничение `LIMIT`.

## Структура проекта

```
SQL_simulation/
├── CMakeLists.txt              # настройка сборки (CMake >= 3.10, C++17)
├── include/
│   └── sqlsim/
│       ├── csv.h               # классы Table и CsvReader
│       └── sql.h               # SelectQuery, SqlEngine, вспомогательные функции
├── src/
│   ├── main.cpp                # главный цикл REPL
│   ├── csv.cpp                 # чтение и печать CSV
│   └── sql.cpp                 # разбор и выполнение команд
└── tests/
    └── data/
        └── students.csv        # тестовые данные
```

## Сборка (out-of-source)

```bash
cmake -S . -B build      # конфигурация (создаёт каталог build/)
cmake --build build      # компиляция
```

## Запуск

```bash
./build/sqlsim
```

Программа запускает интерактивный цикл с приглашением `SQL>`. Для выхода —
команда `exit` (или `quit`), либо Ctrl+D (конец ввода).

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

## Ограничения

- В `WHERE` нет скобок: приоритет фиксирован (`AND` выше `OR`).
- Значение в условии не должно содержать пробелов.
- `AND`/`OR` нельзя использовать как имя колонки или значение.
- Нет `ORDER BY`, `GROUP BY`, `JOIN`, `INSERT`/`UPDATE`/`DELETE`.

## Сторонние библиотеки

Не используются — проект собирается только стандартной библиотекой C++17.
