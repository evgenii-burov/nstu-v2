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
		LexicalAnalyzer lx(static_table, dynamic_table);
		lx.tokenize(FileNames::C_PROGRAM_FILE_NAME);

		GrammarParser gp(static_table, PARSING_TABLE);

		gp.print_nullable();
		gp.print_first();
		gp.print_follow();
		gp.print_parsing_table();

		dynamic_table.output_table(std::cout);
		//DynamicTable dt;
		//dt.read_from_file("dynamic_table.txt");
		//dt.output_table(std::cout);
		//std::cout << "\n";

		SyntaxAnalyzer s(static_table, dynamic_table, PARSING_TABLE);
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
