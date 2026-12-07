#include "modules/lexical_analyzer.h"
#include "modules/grammar_parser.h"
#include "modules/syntax_analyzer.h"
#include "modules/asm_generator.h"
#include "modules/error_handling.h"

int main()
{
	try
	{ 
		CerrToFile errors(ERROR_FILE);
		LexicalAnalyzer lx(static_table, dynamic_table);
		lx.tokenize(FileNames::C_PROGRAM_FILE);

		GrammarParser gp(static_table, PARSING_TABLE);

		gp.print_nullable();
		gp.print_first();
		gp.print_follow();
		gp.print_parsing_table();

		dynamic_table.read_from_file(FileNames::DYNAMIC_TABLE_OUTPUT);
		dynamic_table.output_table(std::cout);
		std::cout << "\n";
		
		SyntaxAnalyzer s(static_table, dynamic_table, PARSING_TABLE);
		s.parse(FileNames::TOKENS_OUTPUT);
		if (ErrorReporter::error_count > 0)
			throw std::runtime_error("Translation stopped because errors were found");

		AsmGenerator gen(FileNames::POLIZ_OUTPUT);
		gen.generate(FileNames::ASSEMBLY_OUTPUT);
	}

	catch (const std::exception& e)
	{
		std::cout << "Translation terminated: "
			<< e.what() << '\n';

		return 1;
	}

	return 0;
}
