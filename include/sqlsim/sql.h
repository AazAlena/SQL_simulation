#ifndef SQLSIM_SQL_H
#define SQLSIM_SQL_H

#include <string>
#include <vector>

namespace sqlsim {

// Одно условие WHERE: колонка, оператор, значение.
struct Condition {
    std::string column;
    std::string op;      // = != < > <= >=
    std::string value;

    // Проверяет, удовлетворяет ли значение ячейки условию.
    bool matches(const std::string& cell) const;
    // Проверяет, что оператор сравнения поддерживается.
    static bool isValidOperator(const std::string& op);

private:
    static bool isNumber(const std::string& s);
    static bool compare(const std::string& a, const std::string& op,
                        const std::string& b);
};

// Логическая связка между соседними условиями WHERE.
enum class LogicOp { And, Or };

// Результат разбора команды SELECT.
struct SelectQuery {
    std::string tableName;              // имя csv-файла после FROM
    std::vector<std::string> columns;   // пусто = выбрать все колонки (*)
    std::vector<Condition> conditions;  // пусто = без WHERE
    std::vector<LogicOp> combiners;     // combiners[i] связывает conditions[i] и conditions[i+1]
    int limit = -1;                     // -1 = без ограничения

    // Проверяет условие WHERE для строки с учётом приоритета AND > OR.
    bool matches(const std::vector<std::string>& row,
                 const std::vector<int>& conditionColumns) const;
};

// Разбор и выполнение SQL-подобных команд.
class SqlEngine {
public:
    // Точка входа: выполняет одну команду. Возвращает false, если нужно
    // завершить работу (команды exit/quit).
    bool execute(const std::string& command);

private:
    SelectQuery parseSelect(const std::vector<std::string>& tokens) const;
    void executeSelect(const SelectQuery& query) const;

    static std::string toLower(std::string s);
    static std::vector<std::string> tokenize(const std::string& command);
    static bool isNonNegativeInteger(const std::string& s);
};

} // namespace sqlsim

#endif // SQLSIM_SQL_H
