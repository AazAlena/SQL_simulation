#ifndef SQLSIM_CSV_H
#define SQLSIM_CSV_H

#include <string>
#include <vector>

namespace sqlsim {

// Таблица: заголовок (имена колонок) и строки данных.
// Все значения хранятся как строки; приведение к числам — задача парсера SQL.
class Table {
public:
    Table() = default;
    Table(std::vector<std::string> columns,
          std::vector<std::vector<std::string>> rows);

    const std::vector<std::string>& columns() const { return columns_; }
    const std::vector<std::vector<std::string>>& rows() const { return rows_; }

    // Индекс колонки по имени; -1, если такой колонки нет.
    int columnIndex(const std::string& name) const;
    // Количество колонок.
    int width() const;

private:
    std::vector<std::string> columns_;
    std::vector<std::vector<std::string>> rows_;
};

// Чтение CSV-файлов и печать таблиц.
class CsvReader {
public:
    // Разбивает строку CSV на поля с учётом кавычек и "" внутри поля.
    std::vector<std::string> parseLine(const std::string& line) const;
    // Читает файл целиком; первая строка интерпретируется как заголовок.
    Table read(const std::string& filename) const;
    // Печатает таблицу, показывая только колонки с указанными индексами.
    void print(const Table& table, const std::vector<int>& columns) const;
};

} // namespace sqlsim

#endif // SQLSIM_CSV_H
