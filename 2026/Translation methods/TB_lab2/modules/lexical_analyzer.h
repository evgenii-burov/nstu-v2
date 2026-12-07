#pragma once
#include <iostream>
#include <string>
#include <fstream>
#include <vector>
#include <set>
#include "modules/static_table.h"
#include "modules/dynamic_table.h"
#include "modules/grammar.h"
#include "modules/error_handling.h"

class LexicalAnalyzer {
private:
	StaticTable &static_table;

	DynamicTable &dynamic_table;

	// symbol, line
	std::vector<std::pair<symbol, int>> tokens;

	enum states { S, ID, NUMBER, CONST, DELIMITER, OPERATOR, ERROR };

	std::set<char> operator_character_table{ '+','-', '*', '=', '!', '<'};
	std::set<char> delimiter_table{ ';',':','(',')','{','}' };

	bool is_id_start(char ch) {
		return std::islower(ch) || (ch == '_');
	}

	bool is_whitespace(char ch) {
		return ch == ' ' || ch == '\n' || ch == '\t' || ch == '\0';
	}

	bool is_id_character(char ch) {
		return std::islower(ch) || std::isupper(ch) || std::isdigit(ch) || ch == '_';
	}

	bool is_delimiter(char ch) {
		return delimiter_table.contains(ch);
	}

	bool is_operator_character(char ch) {
		return operator_character_table.contains(ch);
	}

	bool is_const_character(char ch) {
		return std::isupper(ch) || std::isdigit(ch) || ch == '_';
	}

	bool is_operator_lexeme(std::string s) {
		return static_table.find(s) != -1;
	}

	bool is_legal_symbol(char ch) {
		return std::isupper(ch) ||
			std::islower(ch) ||
			std::isdigit(ch) ||
			is_operator_character(ch) ||
			is_delimiter(ch) ||
			is_whitespace(ch);
	}

public:
	LexicalAnalyzer(StaticTable& s, DynamicTable& d)
		: static_table(s),
		dynamic_table(d),
		tokens({})
	{};

	void tokenize(std::string file_name) {
		std::ifstream input_stream(file_name);

		if (!input_stream)
		{
			ErrorReporter::report(TranslatorStages::LEXER, 0, "Error opening c program file", ErrorLevel::FATAL);
		}

		char ch;
		std::string error_sequence;
		std::string error_msg = "default_error";
		std::pair<int, int> error_pos;

		int cur_line = 1;
		int cur_offset = 0;

		enum states current_state = S;

		while (!input_stream.eof()) {
			switch (current_state) {
			case S:
			{
				ch = input_stream.get();
				//std::cout << "~" << ch << '\n';
				cur_offset++;
				while (is_whitespace(ch)) {
					if (ch == '\n') {
						cur_line++;
						cur_offset = 0;
					}
					ch = input_stream.get();
					//std::cout << "~" << ch << '\n';
					cur_offset++;
				}

				if (is_id_start(ch)) {
					current_state = ID;
				}

				else if (std::isdigit(ch)){
					current_state = NUMBER;
				}

				else if (std::isupper(ch)) {
					current_state = CONST;
				}

				else if (is_delimiter(ch)) {
					current_state = DELIMITER;
				}

				else if (is_operator_character(ch)) {
					current_state = OPERATOR;
				}

				else {
					current_state = ERROR;
					error_sequence = ch;
					error_msg = "Unknown symbol";
					error_pos = { cur_line, cur_offset };
					while (!is_legal_symbol(input_stream.peek()) && !input_stream.eof())
					{
						error_sequence += input_stream.get();
						cur_offset++;
					}
				}
				break;
			}
			case ID:
			{
				std::string identifier(1, ch);
				while (is_id_character(input_stream.peek())) {
					ch = input_stream.get(); // ch = ??????
					//std::cout << "~" << ch << '\n';
					cur_offset++;
					identifier += ch;
				}

				//process identifier
				int identifier_index = static_table.find(identifier);
				if (identifier_index == -1) {
					identifier_index = dynamic_table.insert(identifier, "int", symbol_type::ID, "-");
					tokens.push_back({ { symbol_type::ID, identifier_index }, cur_line });
				}
				else {
					tokens.push_back({ { symbol_type::KEYWORD, identifier_index }, cur_line });
				}

				current_state = S;
				break;
			}
			case NUMBER:
			{
				if (ch == '0' && std::isdigit(input_stream.peek())) {
					current_state = ERROR;
					error_sequence = ch;
					while (std::isdigit(input_stream.peek())) {
						ch = input_stream.get();
						cur_offset++;
						error_sequence += ch;
					}
					while (is_id_character(input_stream.peek())) {
						ch = input_stream.get();
						cur_offset++;
						error_sequence += ch;
					}
					error_msg = "Invalid integer literal";
					error_pos = { cur_line, cur_offset - (int)error_sequence.size() + 1 };
					break;
				}
				std::string number(1, ch);
				while (std::isdigit(input_stream.peek())) {
					ch = input_stream.get();
					//std::cout << "~" << ch << '\n';
					cur_offset++;
					number += ch;
				}
				if (is_id_character(input_stream.peek())) {	// checks for letters, underscores and digits
					ch = input_stream.get();				// (shouldn't be a digit since the
					//std::cout << "~" << ch << '\n';
					cur_offset++;							// above while loop would've processed it)
					current_state = ERROR;
					error_sequence = ch;
					error_msg = "Expected a number";
					error_pos = { cur_line, cur_offset-1 };
					while (is_id_character(input_stream.peek())) {
						input_stream.get();
					}
					break;
				}

				//process number
				int number_index = dynamic_table.insert(number, "int", symbol_type::INT_LITERAL, number);
				tokens.push_back({ { symbol_type::INT_LITERAL, number_index }, cur_line });

				current_state = S;
				break;
			}
			case CONST:
			{
				std::string const_str(1, ch);
				while (is_const_character(input_stream.peek())) {
					ch = input_stream.get();
					//std::cout << "~" << ch << '\n';
					cur_offset++;
					const_str += ch;
				}
				if (std::islower(input_stream.peek())) {
					current_state = ERROR;
					error_sequence = const_str;
					error_msg = "Const identifier must consist of uppercase letters and \'_\' ";
					while (is_id_character(input_stream.peek())) {
						ch = input_stream.get();
						cur_offset++;
						error_sequence += ch;
					}
					error_pos = { cur_line, cur_offset - (int)error_sequence.size() + 1 };
					break;
				}

				//process const
				int const_index = dynamic_table.insert(const_str, "int", symbol_type::CONST_ID, "-");
				tokens.push_back({ { symbol_type::CONST_ID, const_index }, cur_line });

				current_state = S;
				break;
			}
			case DELIMITER:
			{
				//process delimiter
				int delimiter_index = static_table.find(std::string(1, ch));
				tokens.push_back({ { symbol_type::DELIMITER, delimiter_index }, cur_line });

				current_state = S;
				break;
			}
			case OPERATOR:
			{
				std::string operator_str(1, ch);
				while (is_operator_character(input_stream.peek())) {
					ch = input_stream.get();
					operator_str += ch;
					cur_offset++;
				}
				int operator_index = static_table.find(operator_str);
				if(operator_index == -1) {
					current_state = ERROR;
					error_msg = "Unknown operator";
					error_sequence = operator_str;
					error_pos = { cur_line, cur_offset - (int)operator_str.size() + 1 };
					break;
				}
				else
				{
					tokens.push_back({ { static_table.at(operator_index).first, operator_index }, cur_line });
				}
				current_state = S;
				break;
			}
			case ERROR:
			{
				ErrorReporter::report(TranslatorStages::LEXER, error_pos.first,
					error_msg + ": '" + error_sequence + "'", ErrorLevel::ERROR);
				current_state = S;
				break;
			}
			}
		}
		input_stream.close();

		std::ofstream output_stream(FileNames::DYNAMIC_TABLE_OUTPUT);
		dynamic_table.output_table(output_stream);
		output_stream.close();

		output_stream.open(FileNames::TOKENS_OUTPUT);
		for (const auto token : tokens) {
			output_stream << token.first.type << '\t' << token.first.index << '\t' << token.second << '\n';
		}
		output_stream.close();


	}
};