#include <clocale>
#include "lexical_analyzer.h"
#include "grammar_parser.h"
#include "syntax_analyzer.h"
#include "asm_generator.h"
#include "error_handling.h"

int main()
{
	CerrToFile errors(ERROR_FILE);
	LexicalAnalyzer lx;
	lx.tokenize("test_program2.txt");

	GrammarParser gp;

	gp.print_nullable();
	gp.print_first();
	gp.print_follow();
	gp.print_parsing_table();

	DynamicTable dt;
	dt.read_from_file("dynamic_table.txt");
	dt.output_table(std::cout);

	SyntaxAnalyzer s;
	s.parse("tokens.txt");

	AsmGenerator::write("program.asm", s.get_poliz());

	return 0;
}
