#include "sqlsim/sql.h"

#include <iostream>
#include <string>

int main() {
    sqlsim::SqlEngine engine;

    std::string line;
    while (true) {
        std::cout << "SQL> " << std::flush;
        if (!std::getline(std::cin, line)) {
            std::cout << '\n';
            break; // конец ввода (EOF)
        }
        if (!engine.execute(line)) {
            break; // exit/quit
        }
    }
    return 0;
}
