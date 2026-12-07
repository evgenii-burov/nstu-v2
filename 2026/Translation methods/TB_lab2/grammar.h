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

enum action_id {
	A_DECLARE, A_INIT_ADDR, A_PUSH_ADDR, A_PUSH_VAR, A_PUSH_CONST,
	A_EXPR_OPEN, A_OP, A_NEG, A_EXPR_CLOSE, A_ASSIGN,
	A_CONST_BEGIN, A_CONST_END, A_DECL_CONST, A_SET_CONST,
	A_SW_BEGIN, A_CASE_TEST, A_DEFAULT, A_BRK, A_SW_END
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
	static constexpr const char* ASSEMBLY_GEN = "Assembly generator";
};

struct FileNames
{
	static constexpr const char* C_PROGRAM_FILE_NAME = "c_program.txt";
};
