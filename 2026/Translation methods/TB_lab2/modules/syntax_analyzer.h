#pragma once
#include <iostream>
#include <vector>
#include <fstream>
#include <stack>
#include <queue>
#include <memory>
#include <string>
#include <set>
#include "modules/grammar.h"
#include "modules/dynamic_table.h"
#include "modules/error_handling.h"

bool compare_symbols(symbol s1, symbol s2)
{
	if (NONSPECIFIC_SYMBOLS.contains(s1.type) && NONSPECIFIC_SYMBOLS.contains(s2.type))
	{
		return s1.type == s2.type;
	}
	return s1.type == s2.type && s1.index == s2.index;
}

// узел дерева разбора
struct Node
{
	symbol sym;                 // нетерминал или терминал
	symbol tok{};               // для терминала: принятый токен
	int line = 0;
	std::vector<Node*> ch;
};

class SyntaxAnalyzer
{
private:
	const StaticTable& static_table;
	const ParsingTable& parsing_table;
	const DynamicTable& dynamic_table;

	std::vector<std::unique_ptr<Node>> pool;   // владеет всеми узлами
	Node* root = nullptr;

	std::vector<std::string> poliz;
	int label_cnt = 0;
	int tmp_cnt = 0;

	std::string readable(symbol sym)
	{
		std::string s;
		int type = sym.type;
		switch (type)
		{
		case symbol_type::ID:            s = "id"; break;
		case symbol_type::CONST_ID:      s = "const_id"; break;
		case symbol_type::INT_LITERAL:   s = "int_literal"; break;
		case symbol_type::EXPR_OPERATOR: s = "operator"; break;
		case symbol_type::EPSILON:       s = "eps"; break;
		case symbol_type::ENDOFFILE:     s = "#"; break;
		default:                         s = static_table.at(sym.index).second;
		}
		return s;
	}

	// ---------- разбор с построением дерева ----------

	Node* make_node(symbol s)
	{
		pool.push_back(std::make_unique<Node>());
		pool.back()->sym = s;
		return pool.back().get();
	}

	// ищет правило: сначала обобщённый ключ, потом точный
	const std::vector<symbol>* find_rule(int nonterminal, const symbol& tok)
	{
		if (NONSPECIFIC_SYMBOLS.count(tok.type) == 1)
		{
			auto it = parsing_table.find({ nonterminal, symbol{ tok.type, NONSPECIFIC_INDEX } });
			if (it != parsing_table.end())
				return &it->second;
		}
		auto it = parsing_table.find({ nonterminal, tok });
		if (it != parsing_table.end())
			return &it->second;
		return nullptr;
	}

	// ---------- текст токена ----------
	std::string text_of(const symbol& t)
	{
		switch (t.type)
		{
		case symbol_type::ID:
		case symbol_type::CONST_ID:
		case symbol_type::INT_LITERAL:
			return dynamic_table.at(t.index).name;
		default:
			return static_table.at(t.index).second;
		}
	}

	// ---------- вспомогательные для обхода дерева ----------

	int NT(const char* name) { return static_table.find(name); }

	bool is_nt(Node* n, const char* name)
	{
		return n && n->sym.type == symbol_type::NONTERMINAL && n->sym.index == NT(name);
	}

	Node* child_nt(Node* n, const char* name)
	{
		if (!n) return nullptr;
		for (auto c : n->ch)
			if (is_nt(c, name)) return c;
		return nullptr;
	}

	// EXPRESSION или CONST_EXPRESSION, что найдётся
	Node* child_expr(Node* n)
	{
		Node* e = child_nt(n, "EXPRESSION");
		return e ? e : child_nt(n, "CONST_EXPRESSION");
	}

	bool is_break(Node* n)
	{
		return n->ch.empty() && n->sym.type == symbol_type::KEYWORD && text_of(n->tok) == "break";
	}

	// терминальные листья поддерева слева направо
	void leaves(Node* n, std::vector<Node*>& v)
	{
		if (n->ch.empty())
		{
			if (n->sym.type != symbol_type::NONTERMINAL && n->sym.type != symbol_type::EPSILON)
				v.push_back(n);
			return;
		}
		for (auto c : n->ch) leaves(c, v);
	}

	void declare_identifier(Node* identifier, bool is_constant,
		std::set<std::string>& declared, int& semantic_errors)
	{
		const std::string name = text_of(identifier->tok);
		if (!declared.insert(name).second)
		{
			ErrorReporter::report(TranslatorStages::SEMANTIC, identifier->line,
				std::string("Повторное объявление ") +
				(is_constant ? "константы '" : "переменной '") + name + "'");
			semantic_errors++;
		}
	}

	void check_identifier_write(Node* identifier, const std::set<std::string>& declared,
		int& semantic_errors)
	{
		const std::string name = text_of(identifier->tok);
		if (declared.count(name) == 0)
		{
			ErrorReporter::report(TranslatorStages::SEMANTIC, identifier->line,
			"Использование необъявленной переменной '" + name + "'");
			semantic_errors++;
		}
	}

	void check_identifier_use(Node* identifier, const std::set<std::string>& declared,
		const std::set<std::string>& initialized, int& semantic_errors)
	{
		const std::string name = text_of(identifier->tok);
		const bool is_constant = identifier->tok.type == symbol_type::CONST_ID;
		if (declared.count(name) == 0)
		{
			ErrorReporter::report(TranslatorStages::SEMANTIC, identifier->line,
				std::string("Использование необъявленной ") +
				(is_constant ? "константы '" : "переменной '") + name + "'");
			semantic_errors++;
		}
		else if (initialized.count(name) == 0)
		{
			ErrorReporter::report(TranslatorStages::SEMANTIC, identifier->line,
				std::string("Использование неинициализированной ") +
				(is_constant ? "константы '" : "переменной '") + name + "'");
			semantic_errors++;
		}
	}

	void check_semantics(Node* node, std::set<std::string>& declared,
		std::set<std::string>& initialized, int& semantic_errors)
	{
		if (!node)
			return;

		if (is_nt(node, "DECLARATION"))
		{
			Node* identifier = node->ch[1];
			declare_identifier(identifier, false, declared, semantic_errors);
			Node* initializer = child_expr(child_nt(node, "OPTIONAL_INIT"));
			for (size_t i = 0; i < node->ch.size(); ++i)
				if (i != 1)
					check_semantics(node->ch[i], declared, initialized, semantic_errors);
			if (initializer)
				initialized.insert(text_of(identifier->tok));
			return;
		}

		if (is_nt(node, "CONST_ASSIGNMENT"))
		{
			Node* identifier = node->ch[2];
			declare_identifier(identifier, true, declared, semantic_errors);
			for (size_t i = 0; i < node->ch.size(); ++i)
				if (i != 2)
					check_semantics(node->ch[i], declared, initialized, semantic_errors);
			initialized.insert(text_of(identifier->tok));
			return;
		}

		if (is_nt(node, "ASSIGNMENT"))
		{
			Node* identifier = node->ch[0];
			check_identifier_write(identifier, declared, semantic_errors);
			check_semantics(child_expr(node), declared, initialized, semantic_errors);
			if (declared.count(text_of(identifier->tok)) != 0)
				initialized.insert(text_of(identifier->tok));
			return;
		}

		if (is_nt(node, "SWITCH"))
		{
			check_semantics(child_expr(node), declared, initialized, semantic_errors);
			const std::set<std::string> initialized_before_switch = initialized;
			std::vector<Node*> cases;
			collect_cases(child_nt(node, "SWITCH_BODY"), cases);
			for (Node* case_node : cases)
			{
				std::set<std::string> branch_initialized = initialized_before_switch;
				check_semantics(child_nt(case_node, "CONST_EXPRESSION"), declared,
					branch_initialized, semantic_errors);
				check_semantics(child_nt(case_node, "LOOP_BLOCK"), declared,
					branch_initialized, semantic_errors);
			}
			initialized = initialized_before_switch;
			return;
		}

		if (node->ch.empty() &&
			(node->sym.type == symbol_type::ID || node->sym.type == symbol_type::CONST_ID))
		{
			check_identifier_use(node, declared, initialized, semantic_errors);
			return;
		}

		for (Node* child : node->ch)
			check_semantics(child, declared, initialized, semantic_errors);
	}

	bool is_statement_list(const symbol& sym)
	{
		return sym.type == symbol_type::NONTERMINAL &&
			(sym.index == NT("BLOCK") || sym.index == NT("LOOP_BLOCK"));
	}

	bool recover_after_statement(
		std::queue<std::pair<symbol, int>>& tokens,
		std::stack<std::pair<symbol, Node*>>& parse_stack)
	{
		while (!tokens.empty() && tokens.front().first.type != symbol_type::ENDOFFILE)
		{
			if (tokens.front().first.type == symbol_type::DELIMITER &&
				text_of(tokens.front().first) == ";")
			{
				tokens.pop();
				while (!parse_stack.empty() && !is_statement_list(parse_stack.top().first))
					parse_stack.pop();
				return !parse_stack.empty();
			}
			tokens.pop();
		}
		return false;
	}

	// ---------- вывод меток и переходов ----------
	std::string label(int l) { return "@m" + std::to_string(l); }
	void emit_label(int l) { poliz.push_back(label(l) + ":"); }
	void emit_jump(const char* kind, int l) { poliz.push_back(label(l)); poliz.push_back(kind); }

	static int prio(const std::string& o)
	{
		if (o == "@neg") return 4;
		if (o == "*") return 3;
		if (o == "+" || o == "-") return 2;
		return 1;                                  // == != <
	}

	// ---------- выражение: листья слева направо -> ПОЛИЗ (алгоритм Дейкстры) ----------
	void gen_expr(Node* e)
	{
		std::vector<Node*> lv;
		leaves(e, lv);
		std::vector<std::string> st;
		bool prev_operand = false;                 // перед этим был операнд или ')'

		for (Node* t : lv)
		{
			std::string s = text_of(t->tok);
			int ty = t->sym.type;
			if (ty == symbol_type::ID || ty == symbol_type::CONST_ID || ty == symbol_type::INT_LITERAL)
			{
				poliz.push_back(s);
				prev_operand = true;
			}
			else if (s == "(")
			{
				st.push_back(s);
				prev_operand = false;
			}
			else if (s == ")")
			{
				while (st.back() != "(") { poliz.push_back(st.back()); st.pop_back(); }
				st.pop_back();
				prev_operand = true;
			}
			else
			{
				if (s == "-" && !prev_operand) s = "@neg";     // унарный минус
				while (!st.empty() && st.back() != "(" &&
					(prio(st.back()) > prio(s) || (prio(st.back()) == prio(s) && s != "@neg")))
				{
					poliz.push_back(st.back());
					st.pop_back();
				}
				st.push_back(s);
				prev_operand = false;
			}
		}
		while (!st.empty()) { poliz.push_back(st.back()); st.pop_back(); }
	}

	// ---------- обход дерева ----------
	// break_label: метка конца ближайшего switch (-1 вне switch)
	void gen(Node* n, int break_label)
	{
		if (!n) return;                            // пустой LOOP_BLOCK / отсутствующий узел

		if (is_nt(n, "ASSIGNMENT"))                // id = EXPRESSION ;
		{
			poliz.push_back("&" + text_of(n->ch[0]->tok));
			gen_expr(child_expr(n));
			poliz.push_back("=");
		}
		else if (is_nt(n, "DECLARATION"))          // int id [= EXPRESSION] ;
		{
			Node* init = child_expr(child_nt(n, "OPTIONAL_INIT"));
			if (init)
			{
				poliz.push_back("&" + text_of(n->ch[1]->tok));
				gen_expr(init);
				poliz.push_back("=");
			}
		}
		else if (is_nt(n, "CONST_ASSIGNMENT"))     // const int c = EXPRESSION ;
		{
			poliz.push_back("&" + text_of(n->ch[2]->tok));
			gen_expr(child_expr(n));
			poliz.push_back("=");
		}
		else if (is_nt(n, "PRINT"))
		{
			Node* operand = child_nt(n, "OPERAND");

			if (!operand)
			{
				ErrorReporter::report(TranslatorStages::PARSER, n->ch[0]->line,
					"POLIZ error: PRINT without OPERAND", ErrorLevel::FATAL);
			}

			std::vector<Node*> lv;
			leaves(operand, lv);

			if (lv.size() != 1)
			{
				ErrorReporter::report(TranslatorStages::PARSER, n->ch[0]->line,
					"POLIZ error: invalid PRINT operand", ErrorLevel::FATAL);
			}

			poliz.push_back(text_of(lv[0]->tok));
			poliz.push_back("print");
		}
		else if (is_nt(n, "SWITCH"))
		{
			int end = label_cnt++;
			std::string t = "@t" + std::to_string(tmp_cnt++);
			poliz.push_back("&" + t);
			gen_expr(child_expr(n));
			poliz.push_back("=");
			gen_cases(child_nt(n, "SWITCH_BODY"), t, end);
			emit_label(end);
		}
		else if (is_break(n))
		{
			emit_jump("@JMP", break_label);
		}
		else
		{
			for (auto c : n->ch) gen(c, break_label);   // S, BLOCK, LOOP_BLOCK, ...
		}
	}

	void collect_cases(Node* n, std::vector<Node*>& cases)
	{
		if (is_nt(n, "CASE") || is_nt(n, "DEFAULT")) { cases.push_back(n); return; }
		for (auto c : n->ch) collect_cases(c, cases);
	}

	void gen_cases(Node* body, const std::string& t, int end)
	{
		std::vector<Node*> cases;
		collect_cases(body, cases);

		int next = -1;                             // метка «не совпало» предыдущего case
		bool first = true;
		for (Node* c : cases)
		{
			if (is_nt(c, "CASE"))
			{
				int body_label = -1;
				if (!first)                        // проваливание из предыдущего тела мимо проверки
				{
					body_label = label_cnt++;
					emit_jump("@JMP", body_label);
				}
				if (next != -1) emit_label(next);

				poliz.push_back(t);
				gen_expr(child_nt(c, "CONST_EXPRESSION"));
				poliz.push_back("==");
				next = label_cnt++;
				emit_jump("@JZ", next);

				if (body_label != -1) emit_label(body_label);
				gen(child_nt(c, "LOOP_BLOCK"), end);
				first = false;
			}
			else                                   // default
			{
				if (next != -1) { emit_label(next); next = -1; }
				gen(child_nt(c, "LOOP_BLOCK"), end);
			}
		}
		if (next != -1) emit_label(next);          // нет default: не совпало -> конец
	}

public:

	SyntaxAnalyzer(StaticTable &STATIC_TABLE, DynamicTable &DYNAMIC_TABLE, ParsingTable &PARSING_TABLE)
		: static_table(STATIC_TABLE), dynamic_table(DYNAMIC_TABLE), parsing_table(PARSING_TABLE)
	{}

	void parse(std::string file_name)
	{
		std::ifstream input_stream(file_name);
		if (!input_stream)
			ErrorReporter::report(TranslatorStages::PARSER, 0,
				"Error opening token file", ErrorLevel::FATAL);

		std::queue<std::pair<symbol, int>> tokens;

		int token_index = 0;
		int token_type = 0;
		int line_number = 0;

		while (input_stream >> token_type >> token_index >> line_number)
		{
			tokens.push({ { token_type, token_index }, line_number });
			std::cout << "token:" << readable({ token_type, token_index }) << '\n';
		}
		tokens.push({ { symbol_type::ENDOFFILE, -1 }, line_number + 1 });

		// стек хранит символ и соответствующий ему узел дерева
		std::stack<std::pair<symbol, Node*>> parse_stack;

		root = make_node(symbol{ symbol_type::NONTERMINAL, static_table.find("S") });
		parse_stack.push({ symbol{ symbol_type::ENDOFFILE, -1 }, nullptr });
		parse_stack.push({ root->sym, root });

		int count = 0;
		int syntax_errors = 0;

		while (!parse_stack.empty() &&
			!compare_symbols(parse_stack.top().first, symbol{ ENDOFFILE, -1 }))
		{
			count++;
			symbol top = parse_stack.top().first;
			Node* node = parse_stack.top().second;

			std::cout << count << " stack:\t" << readable(top) << '\t';
			std::cout << "token:" << readable(tokens.front().first) << '\n';

			// терминал
			if (top.type != symbol_type::NONTERMINAL && top.type != symbol_type::ACTION)
			{
				if (compare_symbols(top, tokens.front().first))
				{
					node->tok = tokens.front().first;
					node->line = tokens.front().second;
					parse_stack.pop();
					tokens.pop();
				}
				else
				{
					ErrorReporter::report(TranslatorStages::PARSER, tokens.front().second,
						"Expected symbol: " + readable(top) +
						", found: " + readable(tokens.front().first));
					syntax_errors++;
					if (!recover_after_statement(tokens, parse_stack))
						break;
				}
				continue;
			}
			// нетерминал
			else if (top.type != symbol_type::ACTION)
			{
				const std::vector<symbol>* rule_ptr = find_rule(top.index, tokens.front().first);
				if (rule_ptr == nullptr)
				{
					ErrorReporter::report(TranslatorStages::PARSER, tokens.front().second,
						"Parsing table lacks a rule for " + readable(top) +
						" and token " + readable(tokens.front().first));
					syntax_errors++;
					if (!recover_after_statement(tokens, parse_stack))
						break;
					continue;
				}

				parse_stack.pop();
				const std::vector<symbol>& rule = *rule_ptr;

				if (compare_symbols(rule[0], symbol{ symbol_type::EPSILON, NONSPECIFIC_INDEX }))
					continue;                          // у узла нет детей

				for (const auto& s : rule)
					node->ch.push_back(make_node(s));
				for (int i = (int)node->ch.size() - 1; i >= 0; i--)
					parse_stack.push({ node->ch[i]->sym, node->ch[i] });
			}
			// действие
			else
			{
				parse_stack.pop();

			}
		}

		if (syntax_errors > 0)
			throw std::runtime_error("Syntax analysis failed");

		if (tokens.front().first.type != symbol_type::ENDOFFILE)
		{
			ErrorReporter::report(TranslatorStages::PARSER, tokens.front().second,
				"Unexpected tokens after end of program");
			throw std::runtime_error("Syntax analysis failed");
		}

		std::set<std::string> declared_identifiers;
		std::set<std::string> initialized_identifiers;
		int semantic_errors = 0;
		check_semantics(root, declared_identifiers, initialized_identifiers, semantic_errors);
		if (semantic_errors > 0)
			throw std::runtime_error("Semantic analysis failed");

		// ПОЛИЗ
		poliz.clear();
		label_cnt = 0;
		tmp_cnt = 0;
		gen(root, -1);
		std::ofstream output_stream(FileNames::POLIZ_OUTPUT);
		print_poliz(std::cout);
		print_poliz(output_stream);
	}

	void print_poliz(std::ostream &output_stream)
	{
		output_stream << "\nPOLIZ:\n";
		for (const auto& s : poliz)
		{
			output_stream << s;
			bool end_of_line = (s == "@JZ" || s == "@JMP" || s == "=" || s.back() == ':' || s == "print");
			output_stream << (end_of_line ? '\n' : ' ');
		}
	}

	const std::vector<std::string>& get_poliz() const { return poliz; }
	int temp_count() const { return tmp_cnt; }     // сколько переменных t0..tN нужно объявить в .data
};