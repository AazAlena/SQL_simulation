#!/usr/bin/env python3
"""CLI-тесты REPL: запускают sqlsim и проверяют stdout/stderr/код возврата."""

import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BINARY = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "build" / "sqlsim"

passed = 0
failed = 0


def check(condition, name):
    global passed, failed
    if condition:
        passed += 1
    else:
        failed += 1
        print(f"FAIL: {name}")


def run(inp):
    return subprocess.run(
        [str(BINARY)],
        input=inp,
        text=True,
        encoding="utf-8",
        errors="replace",
        capture_output=True,
        cwd=str(ROOT),
    )


def main():
    # Успешный SELECT + выход по exit.
    r = run("SELECT name FROM tests/data/students.csv WHERE grade = 5\nexit\n")
    check(r.returncode == 0, "select: код 0")
    check("Alice" in r.stdout, "select: Alice")
    check("Carol" in r.stdout, "select: Carol")
    check("Bob" not in r.stdout, "select: Bob отфильтрован")
    check(r.stderr == "", "select: без stderr")

    # exit завершает работу, выводится только приглашение.
    r = run("exit\n")
    check(r.returncode == 0, "exit: код 0")
    check(r.stdout == "SQL> ", "exit: только приглашение")
    check(r.stderr == "", "exit: без stderr")

    # quit — то же самое.
    r = run("quit\n")
    check(r.returncode == 0, "quit: код 0")

    # EOF без exit: команда выполняется, затем корректный выход.
    r = run("SELECT name FROM tests/data/students.csv WHERE grade = 4\n")
    check(r.returncode == 0, "EOF: код 0")
    check("Bob" in r.stdout, "EOF: команда выполнена")
    check(r.stdout.endswith("SQL> \n"), "EOF: завершение по концу ввода")

    # Неизвестная команда: ошибка в stderr, цикл продолжается.
    r = run("DELETE\n")
    check(r.returncode == 0, "неизвестная команда: код 0")
    check("неизвестная команда" in r.stderr, "неизвестная команда: stderr")

    # Отсутствующий файл: ошибка в stderr, без падения.
    r = run("SELECT * FROM tests/data/no_such_file.csv\n")
    check(r.returncode == 0, "нет файла: код 0")
    check("ошибка" in r.stderr, "нет файла: stderr")

    # Несколько команд подряд.
    r = run(
        "SELECT name FROM tests/data/students.csv WHERE grade = 4\n"
        "SELECT name FROM tests/data/students.csv WHERE grade = 5\n"
        "exit\n"
    )
    check(r.returncode == 0, "несколько команд: код 0")
    check("Bob" in r.stdout, "несколько команд: Bob")
    check("Alice" in r.stdout, "несколько команд: Alice")

    # Пустой ввод (сразу EOF).
    r = run("")
    check(r.returncode == 0, "пустой ввод: код 0")
    check(r.stdout == "SQL> \n", "пустой ввод: приглашение и перевод строки")

    print(f"passed: {passed}, failed: {failed}")
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
