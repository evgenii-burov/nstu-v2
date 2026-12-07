#pragma once
#include <map>
#include <set>

enum symbol_type {
	ID,
	CONST_ID,
	INT_LITERAL,
	DELIMITER,
	EXPR_OPERATOR,
	ASGN_OPERATOR,
	OPERATOR_CH,
	KEYWORD,
	EPSILON,
	NONTERMINAL,
	ENDOFFILE,
	ACTION
};

// specifies any grammar symbol,
// for some symbols like expr operator, due to the specifics of the grammar,
// only the type matters
struct symbol {
	// symbol type
	int type;
	// index in the corresponding table,
	// table contains pairs of symbol_types and corresponding symbol strings
	int index;

	bool operator<(const symbol& other) const
	{
		if (type != other.type)
			return type < other.type;
		return index < other.index;
	}

	friend std::ostream& operator<<(std::ostream& os, const symbol& s)
	{
		os << s.type << " " << s.index;
		return os;
	}
};

std::set<int> NONSPECIFIC_SYMBOLS = std::set<int>({ ID, CONST_ID, INT_LITERAL, EXPR_OPERATOR, EPSILON, ENDOFFILE });


const int NONSPECIFIC_INDEX = -1;

using ParsingTable = std::map<std::pair<int, symbol>, std::vector<symbol>>;

inline ParsingTable PARSING_TABLE{};

struct TranslatorStages
{
	static constexpr const char* LEXER = "Lexer";
	static constexpr const char* PARSER = "Parser";
	static constexpr const char* SEMANTIC = "Semantic analyzer";
	static constexpr const char* ASSEMBLY_GEN = "Assembly generator";
};

struct FileNames
{
	static constexpr const char* GRAMMAR_FILE = "input_files/grammar_for_parsing.txt";
	static constexpr const char* C_PROGRAM_FILE = "input_files/c_program.txt";
	static constexpr const char* STATIC_TABLE_INIT = "input_files/static_characters.txt";
	static constexpr const char* TOKENS_OUTPUT = "output_files/tokens.txt";
	static constexpr const char* DYNAMIC_TABLE_OUTPUT = "output_files/dynamic_table.txt";
	static constexpr const char* POLIZ_OUTPUT = "output_files/poliz.txt";
	static constexpr const char* ASSEMBLY_OUTPUT = "output_files/program.asm";
};
