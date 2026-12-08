#ifndef SQLSIM_CSV_H
#define SQLSIM_CSV_H

#include <string>
#include <vector>

using namespace std;

namespace sqlsim {

// Таблица: заголовок (имена колонок) и строки данных.
// Все значения хранятся как строки; приведение к числам — задача парсера SQL.
class Table {
	public:
		Table() = default;
		Table(vector<string> columns,
		      vector<vector<string>> rows);

		const vector<string>& columns() const { return columns_; }
		const vector<vector<string>>& rows() const { return rows_; }

		// Индекс колонки по имени; -1, если такой колонки нет.
		int columnIndex(const string& name) const;
		// Количество колонок.
		int width() const;

	private:
		vector<string> columns_;
		vector<vector<string>> rows_;
};

// Чтение CSV-файлов и печать таблиц.
class CsvReader {
	public:
		// Разбивает строку CSV на поля с учётом кавычек и "" внутри поля.
		vector<string> parseLine(const string& line) const;
		// Читает файл целиком; первая строка интерпретируется как заголовок.
		Table read(const string& filename) const;
		// Печатает таблицу, показывая только колонки с указанными индексами.
		void print(const Table& table, const vector<int>& columns) const;
};

} // namespace sqlsim

#endif // SQLSIM_CSV_H
