#include "sqlsim/csv.h"
#include "sqlsim/sql.h"

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace sqlsim {

std::string toLower(std::string s) {
    for (char& c : s) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c + ('a' - 'A'));
        }
    }
    return s;
}

std::vector<std::string> tokenize(const std::string& command) {
    std::vector<std::string> tokens;
    std::stringstream ss(command);
    std::string token;
    while (ss >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

bool isNumber(const std::string& s) {
    if (s.empty()) {
        return false;
    }
    size_t i = 0;
    if (s[i] == '-' || s[i] == '+') {
        ++i;
    }
    bool hasDigit = false;
    bool hasDot = false;
    for (; i < s.size(); ++i) {
        const char c = s[i];
        if (c >= '0' && c <= '9') {
            hasDigit = true;
        } else if (c == '.' && !hasDot) {
            hasDot = true;
        } else {
            return false;
        }
    }
    return hasDigit;
}

bool compare(const std::string& a, const std::string& op, const std::string& b) {
    if (isNumber(a) && isNumber(b)) {
        const double x = std::stod(a);
        const double y = std::stod(b);
        if (op == "=")  return x == y;
        if (op == "!=") return x != y;
        if (op == "<")  return x < y;
        if (op == ">")  return x > y;
        if (op == "<=") return x <= y;
        if (op == ">=") return x >= y;
    } else {
        if (op == "=")  return a == b;
        if (op == "!=") return a != b;
        if (op == "<")  return a < b;
        if (op == ">")  return a > b;
        if (op == "<=") return a <= b;
        if (op == ">=") return a >= b;
    }
    return false; // неизвестный оператор
}

namespace {
// Проверяет, что строка состоит только из цифр (неотрицательное целое).
bool isNonNegativeInteger(const std::string& s) {
    if (s.empty()) {
        return false;
    }
    for (char c : s) {
        if (c < '0' || c > '9') {
            return false;
        }
    }
    return true;
}

// Проверяет, что оператор сравнения поддерживается.
bool isValidOperator(const std::string& op) {
    return op == "=" || op == "!=" || op == "<" ||
           op == ">" || op == "<=" || op == ">=";
}

// Проверяет условие WHERE для строки с учётом приоритета AND > OR.
// Условивя разбиваются на OR-группы, внутри каждой группы выполняется AND.
bool evaluateWhere(const std::vector<std::string>& row,
                   const SelectQuery& q,
                   const std::vector<int>& condCols) {
    bool group = true; // результат текущей AND-группы
    for (size_t i = 0; i < q.conditions.size(); ++i) {
        if (i > 0 && q.combiners[i - 1] == LogicOp::Or) {
            if (group) {
                return true; // хотя бы одна AND-группа уже дала true
            }
            group = true; // начинаем новую группу
        }
        const int idx = condCols[i];
        if (idx < 0 || idx >= static_cast<int>(row.size())) {
            throw std::invalid_argument("неполная строка данных");
        }
        if (!compare(row[idx], q.conditions[i].op, q.conditions[i].value)) {
            group = false;
        }
    }
    return group;
}
} // namespace

SelectQuery SqlEngine::parseSelect(const std::vector<std::string>& tokens) const {
    SelectQuery q;

    if (tokens.empty() || toLower(tokens[0]) != "select") {
        throw std::invalid_argument("ожидается команда SELECT");
    }

    // Индексы служебных слов FROM / WHERE / LIMIT.
    int fromIdx = -1;
    int whereIdx = -1;
    int limitIdx = -1;
    for (int i = 1; i < static_cast<int>(tokens.size()); ++i) {
        const std::string low = toLower(tokens[i]);
        if (low == "from" && fromIdx == -1) {
            fromIdx = i;
        } else if (low == "where" && whereIdx == -1) {
            whereIdx = i;
        } else if (low == "limit" && limitIdx == -1) {
            limitIdx = i;
        }
    }

    if (fromIdx == -1) {
        throw std::invalid_argument("в команде нет FROM");
    }

    // Проверка порядка секций: FROM → WHERE → LIMIT.
    if (whereIdx != -1 && whereIdx < fromIdx) {
        throw std::invalid_argument("WHERE должен идти после FROM");
    }
    if (limitIdx != -1 && limitIdx < fromIdx) {
        throw std::invalid_argument("LIMIT должен идти после FROM");
    }
    if (whereIdx != -1 && limitIdx != -1 && limitIdx < whereIdx) {
        throw std::invalid_argument("LIMIT должен идти после WHERE");
    }
    if (whereIdx == fromIdx + 1 || limitIdx == fromIdx + 1) {
        throw std::invalid_argument("после FROM нет имени файла");
    }

    // Список колонок между SELECT и FROM (запятые могут быть внутри токена).
    for (int i = 1; i < fromIdx; ++i) {
        std::string part;
        for (char c : tokens[i]) {
            if (c == ',') {
                if (!part.empty()) {
                    q.columns.push_back(part);
                    part.clear();
                }
            } else {
                part += c;
            }
        }
        if (!part.empty()) {
            q.columns.push_back(part);
        }
    }
    // Если в списке встретилась "*", выбираем все колонки (пустой список).
    bool selectAll = false;
    for (const std::string& c : q.columns) {
        if (c == "*") {
            selectAll = true;
            break;
        }
    }
    if (selectAll) {
        q.columns.clear();
    }

    // Имя таблицы (файла) — один токен после FROM.
    if (fromIdx + 1 >= static_cast<int>(tokens.size())) {
        throw std::invalid_argument("после FROM нет имени файла");
    }
    q.tableName = tokens[fromIdx + 1];

    // Условия WHERE: одна или несколько троек «колонка оператор значение»,
    // соединённых AND/OR. Секция заканчивается перед LIMIT.
    if (whereIdx != -1) {
        const int whereEnd = (limitIdx != -1) ? limitIdx
                                               : static_cast<int>(tokens.size());
        if (whereEnd <= whereIdx + 1) {
            throw std::invalid_argument("пустое условие WHERE");
        }

        int i = whereIdx + 1;
        auto readCondition = [&]() -> Condition {
            if (i + 2 >= whereEnd) {
                throw std::invalid_argument("неполное условие WHERE");
            }
            Condition c{tokens[i], tokens[i + 1], tokens[i + 2]};
            if (!isValidOperator(c.op)) {
                throw std::invalid_argument("неизвестный оператор: " + c.op);
            }
            i += 3;
            return c;
        };

        q.conditions.push_back(readCondition());
        while (i < whereEnd) {
            const std::string comb = toLower(tokens[i]);
            if (comb != "and" && comb != "or") {
                throw std::invalid_argument("ожидается AND или OR: " + tokens[i]);
            }
            ++i;
            q.combiners.push_back(comb == "and" ? LogicOp::And : LogicOp::Or);
            q.conditions.push_back(readCondition());
        }
    }

    // LIMIT — одно неотрицательное целое число.
    if (limitIdx != -1) {
        if (limitIdx + 1 >= static_cast<int>(tokens.size())) {
            throw std::invalid_argument("после LIMIT нет числа");
        }
        const std::string limitToken = tokens[limitIdx + 1];
        if (!isNonNegativeInteger(limitToken)) {
            throw std::invalid_argument("LIMIT должен быть целым неотрицательным числом");
        }
        q.limit = std::stoi(limitToken);
    }

    return q;
}

void SqlEngine::executeSelect(const SelectQuery& q) const {
    CsvReader reader;
    Table table = reader.read(q.tableName);

    // Индексы колонок для вывода.
    std::vector<int> cols;
    if (q.columns.empty()) {
        cols.resize(table.width());
        for (int i = 0; i < table.width(); ++i) {
            cols[i] = i;
        }
    } else {
        for (const std::string& name : q.columns) {
            const int idx = table.columnIndex(name);
            if (idx == -1) {
                throw std::invalid_argument("нет колонки: " + name);
            }
            cols.push_back(idx);
        }
    }

    // Проверяем условия один раз (до обхода строк), чтобы ошибки в колонках
    // и операторах возникали независимо от короткого замыкания.
    std::vector<int> condCols;
    condCols.reserve(q.conditions.size());
    for (const auto& c : q.conditions) {
        if (!isValidOperator(c.op)) {
            throw std::invalid_argument("неизвестный оператор: " + c.op);
        }
        const int idx = table.columnIndex(c.column);
        if (idx == -1) {
            throw std::invalid_argument("нет колонки: " + c.column);
        }
        condCols.push_back(idx);
    }

    // Фильтрация строк по WHERE.
    std::vector<std::vector<std::string>> result;
    for (const auto& row : table.rows()) {
        if (q.conditions.empty() || evaluateWhere(row, q, condCols)) {
            result.push_back(row);
        }
    }

    // Лимит.
    if (q.limit >= 0 && static_cast<int>(result.size()) > q.limit) {
        result.resize(static_cast<size_t>(q.limit));
    }

    // Вывод результата.
    Table resultTable(table.columns(), std::move(result));
    reader.print(resultTable, cols);
}

bool SqlEngine::execute(const std::string& command) {
    std::vector<std::string> tokens = tokenize(command);
    if (tokens.empty()) {
        return true; // пустая команда — ничего не делаем
    }

    const std::string keyword = toLower(tokens[0]);
    if (keyword == "exit" || keyword == "quit") {
        return false;
    }

    try {
        if (keyword == "select") {
            executeSelect(parseSelect(tokens));
        } else {
            std::cerr << "неизвестная команда: " << tokens[0] << '\n';
        }
    } catch (const std::exception& e) {
        std::cerr << "ошибка: " << e.what() << '\n';
    }
    return true;
}

} // namespace sqlsim
