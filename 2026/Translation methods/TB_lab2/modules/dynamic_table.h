#pragma once
#include <string>
#include <vector>
#include <stdexcept>

struct lexeme
{
	std::string name;
	// int
	std::string type;
	// const_id or int_literal
	int token_type;
	std::string value;
};

class DynamicTable
{
private:
	std::vector<lexeme> table;

public:
	DynamicTable() : table({}) {}

	DynamicTable(std::string file_name)
	{
		std::ifstream input_stream(file_name);
		std::string name, var_type, symbol_type, value;
		while (input_stream >> name >> var_type >> symbol_type >> value)
			insert(name, var_type, std::stoi(symbol_type), value);
		input_stream.close();
	}

	lexeme at(int index) const
	{
		return table[index];
	}

	int find(std::string name)
	{
		for (const auto lexem : table)
		{
			if (lexem.name == name)
				return true;
		}
		return false;
	}

	int insert(std::string name, std::string type, int token_type, std::string value)
	{
		for (int i = 0; i < (int)table.size(); i++)
			if (table[i].name == name)
				return i;                       // уже есть: вернуть его индекс

		try {
			std::stoi(value);
		}
		catch (std::invalid_argument) {
			value = "-";
		}
		table.push_back({ name, type, token_type, value });
		return (int)table.size() - 1;
	}

	void output_table(std::ostream& stream) {
		auto dash = [](const std::string& s) { return s.empty() ? std::string("-") : s; };
		for (const auto& entry : table)
		{
			stream << dash(entry.name) << '\t'
				<< dash(entry.type) << '\t'
				<< entry.token_type << '\t'
				<< dash(entry.value) << '\n';
		}
	}

	void read_from_file(std::string file_name)
	{
		auto undash = [](const std::string& s) { return s == "-" ? std::string() : s; };
		std::ifstream input_stream(file_name);
		std::string name, var_type, symbol_type, value;
		while (input_stream >> name >> var_type >> symbol_type >> value)
			table.push_back(lexeme{ undash(name), undash(var_type), std::stoi(symbol_type), undash(value) });
	}
};

DynamicTable dynamic_table;