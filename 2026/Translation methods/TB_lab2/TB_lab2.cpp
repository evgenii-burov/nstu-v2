#include <clocale>
#include "lexical_analyzer.h"
#include "grammar_parser.h"
#include "syntax_analyzer.h"
#include "asm_generator.h"
#include "error_handling.h"

int main()
{
	try
	{ 
		CerrToFile errors(ERROR_FILE);
		LexicalAnalyzer lx;
		lx.tokenize(FileNames::C_PROGRAM_FILE_NAME);

		GrammarParser gp;

		gp.print_nullable();
		gp.print_first();
		gp.print_follow();
		gp.print_parsing_table();

		DynamicTable dt;
		dt.read_from_file("dynamic_table.txt");
		dt.output_table(std::cout);
		std::cout << "\n";

		SyntaxAnalyzer s;
		s.parse("tokens.txt");

		AsmGenerator::write("program.asm", s.get_poliz());
	}

	catch (const std::exception& e)
	{
		std::cout << "Translation terminated: "
			<< e.what() << '\n';

		return 1;
	}

	return 0;
}
