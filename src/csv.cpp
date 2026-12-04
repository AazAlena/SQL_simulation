#include "sqlsim/csv.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace sqlsim {

Table::Table(std::vector<std::string> columns, 
    std::vector<std::vector<std::string>> rows) 
    : columns_(std::move(columns)), rows_(std::move(rows)) {}

int Table::columnIndex(const std::string& name) const {
    for (int i = 0; i < static_cast<int>(columns_.size()); ++i) {
        if (columns_[i] == name) {
            return i;
        }
    }
    return -1;
}

int Table::width() const {
    return static_cast<int>(columns_.size());
}

std::vector<std::string> CsvReader::parseLine(const std::string& line) const {
    std::vector<std::string> fields;
    std::string field;
    bool inQuotes = false;

    for (size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (inQuotes) {
            if (c == '"') {
                // Двойная кавычка внутри поля -> экранированная кавычка.
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    field += '"';
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                field += c;
            }
        } else {
            if (c == '"') {
                inQuotes = true;
            } else if (c == ',') {
                fields.push_back(field);
                field.clear();
            } else {
                field += c;
            }
        }
    }
    fields.push_back(field);
    return fields;
}

Table CsvReader::read(const std::string& filename) const {
    std::ifstream file(filename);
    if (!file) {
        throw std::runtime_error("не удалось открыть файл: " + filename);
    }

    std::vector<std::string> columns;
    std::vector<std::vector<std::string>> rows;

    std::string line;
    if (std::getline(file, line)) {
        columns = parseLine(line); // первая строка — заголовок
    }
    while (std::getline(file, line)) {
        rows.push_back(parseLine(line));
    }

    return Table(std::move(columns), std::move(rows));
}

void CsvReader::print(const Table& table, const std::vector<int>& columns) const {
    // Выбранные индексы колонок; пустой список = все колонки.
    std::vector<int> cols = columns;
    if (cols.empty()) {
        cols.resize(table.width());
        for (int i = 0; i < table.width(); ++i) {
            cols[i] = i;
        }
    }
    

    // Ширина каждой колонки — по самому длинному значению (заголовок + данные).
    // Безопасный доступ к ячейке: если в строке меньше полей, чем в заголовке,
    // считаем ячейку пустой (защита от "кривых" CSV).
    auto cell = [](const std::vector<std::string>& row, int idx) -> const std::string& {
        static const std::string empty;
        return (idx >= 0 && idx < static_cast<int>(row.size())) ? row[idx] : empty;
    };

    std::vector<int> widths(cols.size());
    for (size_t i = 0; i < cols.size(); ++i) {
        widths[i] = static_cast<int>(table.columns()[cols[i]].size());
    }
    for (const auto& row : table.rows()) {
        for (size_t i = 0; i < cols.size(); ++i) {
            const int len = static_cast<int>(cell(row, cols[i]).size());
            if (len > widths[i]) {
                widths[i] = len;
            }
        }
    }

    // Заголовок.
    for (size_t i = 0; i < cols.size(); ++i) {
        if (i > 0) {
            std::cout << "  ";
        }
        std::cout << std::left << std::setw(widths[i]) << table.columns()[cols[i]];
    }
    std::cout << '\n';

    // Разделитель под заголовком.
    for (size_t i = 0; i < cols.size(); ++i) {
        if (i > 0) {
            std::cout << "  ";
        }
        std::cout << std::string(widths[i], '-');
    }
    std::cout << '\n';

    // Данные.
    for (const auto& row : table.rows()) {
        for (size_t i = 0; i < cols.size(); ++i) {
            if (i > 0) {
                std::cout << "  ";
            }
            std::cout << std::left << std::setw(widths[i]) << cell(row, cols[i]);
        }
        std::cout << '\n';
    }
}

} // namespace sqlsim
