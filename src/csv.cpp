#include "sqlsim/csv.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <utility>

using namespace std;

namespace sqlsim {

Table::Table(vector<string> columns,
             vector<vector<string>> rows)
	: columns_(move(columns)), rows_(move(rows)) {}

int Table::columnIndex(const string& name) const {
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

vector<string> CsvReader::parseLine(const string& line) const {
	vector<string> fields;
	string field;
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

Table CsvReader::read(const string& filename) const {
	ifstream file(filename);
	if (!file) {
		throw runtime_error("не удалось открыть файл: " + filename);
	}

	vector<string> columns;
	vector<vector<string>> rows;

	string line;
	if (getline(file, line)) {
		columns = parseLine(line); // первая строка — заголовок
	}
	while (getline(file, line)) {
		rows.push_back(parseLine(line));
	}

	return Table(move(columns), move(rows));
}

void CsvReader::print(const Table& table, const vector<int>& columns) const {
	// Выбранные индексы колонок; пустой список = все колонки.
	vector<int> cols = columns;
	if (cols.empty()) {
		cols.resize(table.width());
		for (int i = 0; i < table.width(); ++i) {
			cols[i] = i;
		}
	}

	// Ширина каждой колонки — по самому длинному значению (заголовок + данные).
	// Безопасный доступ к ячейке: если в строке меньше полей, чем в заголовке,
	// считаем ячейку пустой (защита от "кривых" CSV).
	auto cell = [](const vector<string>& row, int idx) -> const string& {
		static const string empty;
		return (idx >= 0 && idx < static_cast<int>(row.size())) ? row[idx] : empty;
	};

	vector<int> widths(cols.size());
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
			cout << "  ";
		}
		cout << left << setw(widths[i]) << table.columns()[cols[i]];
	}
	cout << '\n';

	// Разделитель под заголовком.
	for (size_t i = 0; i < cols.size(); ++i) {
		if (i > 0) {
			cout << "  ";
		}
		cout << string(widths[i], '-');
	}
	cout << '\n';

	// Данные.
	for (const auto& row : table.rows()) {
		for (size_t i = 0; i < cols.size(); ++i) {
			if (i > 0) {
				cout << "  ";
			}
			cout << left << setw(widths[i]) << cell(row, cols[i]);
		}
		cout << '\n';
	}
}

} // namespace sqlsim
