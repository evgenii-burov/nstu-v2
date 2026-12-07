#pragma once
#include <fstream>
#include <iostream>
#include <string>
#include <stdexcept>

const char* ERROR_FILE = "output_files/errors.txt";

enum class ErrorLevel
{
	WARNING,
	ERROR,
	FATAL
};

// Перенаправляет cerr в файл на время жизни объекта.
struct CerrToFile
{
	std::ofstream file;
	std::streambuf* old;

	explicit CerrToFile(const char* name)
		: file(name), old(std::cerr.rdbuf(file.rdbuf())) {}

	~CerrToFile() { std::cerr.rdbuf(old); }   // вернуть консоль до закрытия файла
};

struct ErrorReporter
{
    static inline int count = 0;
    static inline int error_count = 0;

    static void report(
        const char* stage,
        int line,
        const std::string& msg,
        ErrorLevel level = ErrorLevel::ERROR)
    {
        std::string error = std::string(stage) +
            ": line " + std::to_string(line) +
            ": " + msg;

        // Вывод в файл (через cerr)
        std::cerr << error << '\n';

        // Критические ошибки дополнительно выводим в консоль
        if (level == ErrorLevel::FATAL)
        {
            std::cout << "[FATAL ERROR] " << error << '\n';
        }

        count++;
        if (level != ErrorLevel::WARNING)
            error_count++;

        if (level == ErrorLevel::FATAL)
        {
            throw std::runtime_error(error);
        }
    }
};