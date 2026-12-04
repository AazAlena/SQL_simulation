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
};

// Вспомогательные функции разбора (используются в parseSelect/executeSelect).
std::string toLower(std::string s);
std::vector<std::string> tokenize(const std::string& command);
bool isNumber(const std::string& s);
bool compare(const std::string& a, const std::string& op, const std::string& b);

// Разбор и выполнение SQL-подобных команд.
class SqlEngine {
public:
    // Точка входа: выполняет одну команду. Возвращает false, если нужно
    // завершить работу (команды exit/quit).
    bool execute(const std::string& command);

private:
    SelectQuery parseSelect(const std::vector<std::string>& tokens) const;
    void executeSelect(const SelectQuery& query) const;
};

} // namespace sqlsim

#endif // SQLSIM_SQL_H
