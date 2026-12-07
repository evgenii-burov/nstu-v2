#pragma once
#include <string>
#include <vector>
#include <set>
#include <sstream>
#include <fstream>
#include <iostream>
#include <cstdlib>
#include <cctype>

// Перевод ПОЛИЗ -> MASM (ml.exe), x86 32 бита, Windows.
//
// Формат ПОЛИЗ (его выдаёт SyntaxAnalyzer):
//   имя          значение переменной / константы      -> push dword ptr [v_имя]
//   123          целый литерал                        -> push 123
//   &имя         адрес переменной                     -> push offset v_имя
//   + - * == != < neg =                               -> см. gen_op
//   @mN:         метка                                -> LN:
//   @mN БП       безусловный переход                  -> jmp LN
//   @mN УПЛ      переход, если на стеке 0 (ложь)      -> pop, test, jz LN
//   @tN          временная переменная switch          -> tmpN
//
// Операция '=' ожидает на стеке: [адрес, значение] (значение сверху).
class AsmGenerator
{
public:
	static std::string generate(const std::vector<std::string>& poliz)
	{
		AsmGenerator g(poliz);
		return g.run();
	}

	static void write(const std::string& file_name, const std::vector<std::string>& poliz)
	{
		std::ofstream out(file_name);
		out << generate(poliz);
	}

private:
	const std::vector<std::string>& poliz;
	std::vector<std::string> vars;             // имена для секции .data, в порядке появления
	std::set<std::string> seen;
	std::ostringstream code;

	explicit AsmGenerator(const std::vector<std::string>& p) : poliz(p) {}

	// ---------- классификация токенов ----------
	static bool is_jump(const std::string& s) { return s == "@JMP" || s == "@JZ"; }

	static bool is_op(const std::string& s)
	{
		return s == "+" || s == "-" || s == "*" || s == "==" || s == "!=" ||
			s == "<" || s == "@neg" || s == "=";
	}

	static bool is_print(const std::string& s)
	{
		return s == "print";
	}

	static bool is_number(const std::string& s)
	{
		if (s.empty()) return false;
		for (char c : s) if (!std::isdigit((unsigned char)c)) return false;
		return true;
	}

	static bool is_label_def(const std::string& s) { return s.size() > 2 && s.back() == ':'; }
	static bool is_label_ref(const std::string& s) { return s.size() > 2 && s[0] == '@' && s[1] == 'm' && s.back() != ':'; }
	static bool is_temp(const std::string& s) { return s.size() > 2 && s[0] == '@' && s[1] == 't'; }

	// имя для asm: временные -> tmpN, остальные -> v_имя (чтобы не пересечься с регистрами и ключевыми словами)
	static std::string var_name(const std::string& s)
	{
		return is_temp(s) ? "tmp" + s.substr(2) : "v_" + s;
	}

	static std::string label_name(std::string s)
	{
		if (!s.empty() && s.back() == ':') s.pop_back();
		return "L" + s.substr(2);
	}

	// ---------- вывод ----------
	void ins(const std::string& s) { code << "\t" << s << "\n"; }

	void collect_vars()
	{
		for (std::string s : poliz)
		{
			if (is_jump(s) || is_op(s) || is_number(s) || is_label_def(s) || is_label_ref(s) || is_print(s))
				continue;
			if (s[0] == '&') s = s.substr(1);
			if (seen.insert(s).second) vars.push_back(s);
		}
	}

	void gen_op(const std::string& op)
	{
		if (op == "@neg")
		{
			ins("pop eax");
			ins("neg eax");
			ins("push eax");
		}
		else if (op == "=")
		{
			ins("pop ebx");                    // значение
			ins("pop eax");                    // адрес
			ins("mov dword ptr [eax], ebx");
		}
		else
		{
			ins("pop ebx");                    // правый операнд
			ins("pop eax");                    // левый операнд
			if (op == "+")      ins("add eax, ebx");
			else if (op == "-") ins("sub eax, ebx");
			else if (op == "*") ins("imul eax, ebx");
			else
			{
				ins("cmp eax, ebx");
				ins(op == "==" ? "sete al" : op == "!=" ? "setne al" : "setl al");
				ins("movzx eax, al");
			}
			ins("push eax");
		}
	}

	std::string run()
	{
		collect_vars();

		for (size_t i = 0; i < poliz.size(); i++)
		{
			const std::string& s = poliz[i];

			if (is_label_def(s))
			{
				code << label_name(s) << ":\n";
			}
			else if (is_label_ref(s))
			{
				if (i + 1 >= poliz.size() || !is_jump(poliz[i + 1]))
				{
					std::cerr << "POLIZ error: label " << s << " without jump\n";
					exit(1);
				}
				const std::string& kind = poliz[++i];
				if (kind == "@JMP")
					ins("jmp " + label_name(s));
				else                           // УПЛ
				{
					ins("pop eax");
					ins("test eax, eax");
					ins("jz " + label_name(s));
				}
			}
			else if (is_jump(s))
			{
				std::cerr << "POLIZ error: jump without label\n";
				exit(1);
			}
			else if (is_op(s))
			{
				gen_op(s);
			}
			else if (is_number(s))
			{
				ins("push " + s);
			}
			else if (s[0] == '&')
			{
				ins("push offset " + var_name(s.substr(1)));
			}
			else if (is_print(s))
			{
				ins("pop eax");
				ins("push eax");
				ins("push offset fmt_int");
				ins("call printf");
				ins("add esp, 8");
			}
			else
			{
				ins("push dword ptr [" + var_name(s) + "]");
			}
		}

		std::ostringstream out;
		out << ".386\n";
		out << ".model flat, stdcall\n\n";
		out << "includelib legacy_stdio_definitions.lib\n\n";
		out << "extern printf: proc\n";
		out << "ExitProcess PROTO :DWORD\n";
		out << ".data\n";
		out << "fmt_int db \"%d\", 10, 0\n";

		for (const auto& v : vars)
			out << var_name(v) << " dd 0\n";
		out << "\n.code\n";
		out << "main proc\n";
		out << code.str();
		out << "\tpush 0\n\tcall ExitProcess\n";   // после последней метки обязательно есть инструкция
		out << "main endp\n";
		out << "end main\n";
		return out.str();
	}
};