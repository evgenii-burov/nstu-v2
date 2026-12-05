#pragma once
#include <fstream>
#include <iostream>

const char* ERROR_FILE = "errors.txt";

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
	static void report(const char* stage, int line, const std::string& msg)
	{
		std::cerr << stage << ": line " << line << ": " << msg << '\n';
		count++;
	}
};