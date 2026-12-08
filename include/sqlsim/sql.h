#ifndef SQLSIM_SQL_H
#define SQLSIM_SQL_H

#include <string>
#include <vector>

using namespace std;

namespace sqlsim {

// Одно условие WHERE: колонка, оператор, значение.
struct Condition {
	public:
		string column;
		string op; // = != < > <= >=
		string value;

		// Проверяет, удовлетворяет ли значение ячейки условию.
		bool matches(const string& cell) const;
		// Проверяет, что оператор сравнения поддерживается.
		static bool isValidOperator(const string& op);

	private:
		static bool isNumber(const string& s);
		static bool compare(const string& a, const string& op,
		                    const string& b);
};

// Логическая связка между соседними условиями WHERE.
enum class LogicOp { And, Or };

// Результат разбора команды SELECT.
struct SelectQuery {
	public:
		string tableName;             // имя csv-файла после FROM
		vector<string> columns;       // пусто = выбрать все колонки (*)
		vector<Condition> conditions; // пусто = без WHERE
		vector<LogicOp> combiners;    // combiners[i] связывает conditions[i] и conditions[i+1]
		int limit = -1;               // -1 = без ограничения

		// Проверяет условие WHERE для строки с учётом приоритета AND > OR.
		bool matches(const vector<string>& row,
		             const vector<int>& conditionColumns) const;
};

// Разбор и выполнение SQL-подобных команд.
class SqlEngine {
	public:
		// Точка входа: выполняет одну команду. Возвращает false, если нужно
		// завершить работу (команды exit/quit).
		bool execute(const string& command);

	private:
		SelectQuery parseSelect(const vector<string>& tokens) const;
		void executeSelect(const SelectQuery& query) const;

		static string toLower(string s);
		static vector<string> tokenize(const string& command);
		static bool isNonNegativeInteger(const string& s);
};

} // namespace sqlsim

#endif // SQLSIM_SQL_H
