cmake_minimum_required(VERSION 3.10)

# Название проекта и требуемый язык (находит компилятор C++)
project(sqlsim LANGUAGES CXX)

# Стандарт C++17 (или новее) — компилятору передаётся флаг -std=c++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Список исходных файлов
set(SOURCES
    src/main.cpp
    src/csv.cpp
    src/sql.cpp
)

# Исполняемый файл
add_executable(sqlsim ${SOURCES})

# Подключение публичных заголовков из каталога include/
target_include_directories(sqlsim PRIVATE ${CMAKE_SOURCE_DIR}/include)

# Сторонние библиотеки (пример на будущее — сейчас не используются):
# find_package(SQLite3 REQUIRED)
# target_link_libraries(sqlsim PRIVATE SQLite::SQLite3)

# --- Тесты ---------------------------------------------------------------
# ctest запускает CLI-тест: он вызывает собранный бинарник и проверяет вывод.
enable_testing()
find_program(PYTHON_EXECUTABLE NAMES python3 python)
if(PYTHON_EXECUTABLE)
    add_test(NAME cli
             COMMAND ${PYTHON_EXECUTABLE}
                     ${CMAKE_SOURCE_DIR}/tests/cli_tests.py
                     $<TARGET_FILE:sqlsim>
             WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
else()
    message(STATUS "Python не найден — CLI-тест пропущен")
endif()

# --- Установка и упаковка дистрибутива -----------------------------------
include(GNUInstallDirs)
install(TARGETS sqlsim RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES README.md DESTINATION .)
install(FILES tests/data/students.csv DESTINATION samples)

# Версию передаёт CI из тега (например, v1.0.0), платформу — из матрицы сборки.
set(SQLSIM_VERSION "0.0.0" CACHE STRING "Версия пакета")
string(REGEX REPLACE "^v" "" SQLSIM_VERSION "${SQLSIM_VERSION}")
set(SQLSIM_PLATFORM "${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}"
    CACHE STRING "Платформа для имени пакета")

set(CPACK_PACKAGE_NAME "sqlsim")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "SQL-подобные запросы к CSV-файлам")
set(CPACK_PACKAGE_VERSION "${SQLSIM_VERSION}")
set(CPACK_PACKAGE_FILE_NAME "sqlsim-${SQLSIM_VERSION}-${SQLSIM_PLATFORM}")
set(CPACK_PACKAGE_CHECKSUM "SHA256")
if(WIN32)
    set(CPACK_GENERATOR "ZIP")
else()
    set(CPACK_GENERATOR "TGZ")
endif()
include(CPack)
