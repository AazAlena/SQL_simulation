#include "sqlsim/sql.h"

#include <iostream>
#include <string>

using namespace std;

int main() {
	sqlsim::SqlEngine engine;

	string line;
	while (true) {
		cout << "SQL> " << flush;
		if (!getline(cin, line)) {
			cout << '\n';
			break; // конец ввода (EOF)
		}
		if (!engine.execute(line)) {
			break; // exit/quit
		}
	}
	return 0;
}
