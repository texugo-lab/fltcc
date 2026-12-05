// CUSTOM
#include "../libluacpp/src/lualib.hpp"
#include "config.cpp"
#include "essentials.cpp"
#include "generator.cpp"
#include "lexer.cpp"
#include "parser.cpp"

// STDLIB
#include <pwd.h>
#include <sys/types.h>
#include <unistd.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

std::string getFileContents(std::ifstream file) {
	std::string fileContents;
	std::string str;
	while (std::getline(file, str)) {
		fileContents += str;
		fileContents.push_back('\n');
	}
	return fileContents;
}

// Some of the sources from here now on have some headers, i have put them at the top

// Source - https://stackoverflow.com/a/3418285 ------------------------------------------------------------------------------------------------- //
bool replace(std::string& str, const std::string& from, const std::string& to) {
	size_t start_pos = str.find(from);
	if (start_pos == std::string::npos) return false;
	str.replace(start_pos, from.length(), to);
	return true;
}
// ---------------------------------------------------------------------------------------------------------------------------------------------- //

void exec(const char* cmd) {
	std::cout << "[1;30;3m" << cmd << "[0m" << "\n";
	system(cmd);
}

int versionToInt(std::string version) {
	int finalScore = 0;
	if (!replace(version, ".", "") || !replace(version, ".", "")) {
		return 0;
	}
	finalScore = std::stoi(version);
	finalScore++;
	return finalScore;
}
void run(std::vector<std::string> argv);

#ifndef VERSION
#define VERSION "0.0.0"
#endif

#define ICON                                           \
	"\n"                                               \
	"[1;31m     [1;34m       $       [1;31m   \n"   \
	"[1;31m  @  [1;34m      /$\\      [1;31m  @ \n" \
	"[1;31m @   [1;34m      $#$      [1;31m   @\n"  \
	"[1;31m  @  [1;34m    ,$###$,    [1;31m  @ \n"  \
	"[1;31m   @ [1;34m  ,$#######$,  [1;31m @ \n"   \
	"[1;31m    @[1;34m $##$     $##$ [1;31m@ \n"    \
	"[1;31m     @[1;34m            [1;31m @    \n"  \
	"[1;31m      @[1;31m@@@@@@@@@@@[1;31m@     \n[0m"

#define HELP                                                                                  \
	ICON "[1;34m          fltcc\n"                                                           \
		 "[22;3;30m  (FLoaT Code Compiler)[0m\n\n"                                          \
		 "[1;31mfltcc [22;3;34m<INPUT-FILES> <OPTIONS>[0m -o [3;34m<OUTPUT_FILE>[0m\n\n" \
		 "[1;34mOPTIONS:[0m\n"                                                              \
		 "   [1;31m-i [22;3;34m<INPUT-FILE>[0m adds a new input file\n"                    \
		 "   [1;31m-q             [0m doesn't print messages\n"                             \
		 "   [1;31m-p             [0m doesn't destroy the .fltcc directory\n"               \
		 "   [1;31m-b             [0m build the config in 'fltcc.lua'\n"                    \
		 "   [1;31m-s             [0m doesn't assemble\n"                                   \
		 "   [1;31m-c             [0m doesn't compile\n\n"                                  \
		 "   [1;31m-h             [0m print this help message\n"                            \
		 "   [1;31m-v             [0m print the fltcc version\n\n"

std::vector<std::string> arguments = {
	"-h",
	"-v",
	"-o",
	"-i",
	"-b",
	"-s",
	"-c",
	"-m",
	"-q",
	"-p",
};

#define ARGS_HELP argument == arguments.at(0)
#define ARGS_VERSION argument == arguments.at(1)
#define ARGS_OUTPUT argument == arguments.at(2)
#define ARGS_INPUT argument == arguments.at(3)
#define ARGS_SCRIPT argument == arguments.at(4)
#define ARGS_ASSEMBLE argument == arguments.at(5)
#define ARGS_COMPILE argument == arguments.at(6)
#define ARGS_MESSAGE argument == arguments.at(7)
#define ARGS_QUIET argument == arguments.at(8)
#define ARGS_PRESERVE argument == arguments.at(9)

#define DEFAULT_FILE "fltcc.lua"

enum outputMode {
	FULL = 0,
	NOASSEMBLE,
	NOLINK,
};

std::string homeFolder;
int			main(int argc, char** argv) {
	// Source - https://stackoverflow.com/a/2910392 ------------------------------------------------------------------------------------------------- //
	struct passwd* pw = getpwuid(getuid());

	const char* homedir = pw->pw_dir;
	// ---------------------------------------------------------------------------------------------------------------------------------------------- //

	if (argc == 1) {
		std::cout << HELP << "\n";
		exit(1);
	}

	homeFolder = std::string(homedir);

	std::vector<std::string> args(argv + 1, argv + argc);

	run(args);
	return 0;
}
std::vector<std::string> parseLua();

void run(std::vector<std::string> argv) {
	bool					 quiet = false;
	bool					 preserve = false;
	outputMode				 mode = outputMode::FULL;
	std::string				 outputFile = "a.out";
	std::string				 inputFile;
	std::string				 workingMessage;
	std::vector<std::string> args;
	if (std::filesystem::exists(homeFolder + "/.config/fltcc/config.lua")) {
		for (auto [name, arg] : getConfig(homeFolder)) {
			if (name == "message" && std::holds_alternative<std::string>(arg)) {
				args.push_back("-m");
				args.push_back(std::get<std::string>(arg));
			} else if (name == "quiet" && std::holds_alternative<lua::boolean>(arg) && std::get<lua::boolean>(arg)) {
				args.push_back("-q");
			}
		}
	} else {
		system("mkdir -p ~/.config");
		system("mkdir -p ~/.config/fltcc");

		std::ofstream configFile(homeFolder + "/.config/fltcc/config.lua");
		configFile << "-- GLOBALS:\n"
				   << "--    'FLTCC_VERSION': the current fltcc version\n"
				   << "local config = {\n"
				   << "  -- message = \"fltcc v\" .. FLTCC_VERSION, -- The text that will be displayed after running fltcc\n"
				   << "  -- quiet = false, -- If true, the text will not be displayed\n"
				   << "}\n"
				   << "\n"
				   << "return config";
		configFile.close();
	}
	for (std::string arg : argv) {
		args.push_back(arg);
	}
	for (size_t i = 0; i < args.size(); i++) {
		std::string argument = args.at(i);

		if (ARGS_HELP) {
			std::cout << "" HELP "\n";
			exit(0);
		} else if (ARGS_VERSION) {
			std::cout << VERSION << "\n";
			exit(0);
		} else if (ARGS_OUTPUT) {
			outputFile = args.at(i + 1);
			i++;
		} else if (ARGS_INPUT) {
			inputFile = args.at(i + 1);
			i++;
		}

		else if (ARGS_SCRIPT) {
			run(parseLua());
			exit(0);
		}

		else if (ARGS_ASSEMBLE) mode = outputMode::NOASSEMBLE;
		else if (ARGS_COMPILE) mode = outputMode::NOLINK;

		else if (ARGS_MESSAGE) {
			workingMessage = args.at(i + 1);
			i++;
		}

		else if (ARGS_QUIET) quiet = true;
		else if (ARGS_PRESERVE) preserve = true;

		else {
			if (std::filesystem::exists(argument)) {
				inputFile = argument;
			} else {
				std::cerr << message("File not found: '[0;31m" + argument + "[0m'\n", 31);
				exit(1);
			}
		}
	}
	if (!workingMessage.empty() && !quiet) std::cout << message("[0;32m󰫤 [0m" + workingMessage + "\n", 0);
	exec("mkdir -p .fltcc");

	std::string asmFileName = ".fltcc/" + inputFile + ".asm";
	std::string objFileName = ".fltcc/" + inputFile + ".o";

	if (mode == outputMode::NOASSEMBLE) asmFileName = outputFile;
	if (mode == outputMode::NOLINK) objFileName = outputFile;
	std::string				fileContents = getFileContents(std::ifstream(inputFile));
	Lexer					lexer(std::move(fileContents));
	std::vector<Token>		tokens = lexer.tokenize();
	Parser					parser(std::move(tokens));
	std::optional<NodeProg> parsed = parser.parse();
	Generator				generator(std::move(parsed.value()));
	std::ofstream			asmFile(asmFileName);
	asmFile << generator.gen_prog();
	asmFile.close();

	if (mode != outputMode::NOASSEMBLE) {
		exec(("nasm -felf64 " + asmFileName + " -o " + objFileName).c_str());
		if (mode != outputMode::NOLINK) exec(("ld " + objFileName + " -o " + outputFile).c_str());
	}
	if (preserve == false) exec("rm -rf .fltcc");
}

// Parsing and getting the arguments from lua
std::vector<std::string> parseLua() {
	std::vector<std::string> args;
	lua::L = lua::newstate();
	lua::setGlobal("FLTCC_VERSION", VERSION);

	if (!lua::run(DEFAULT_FILE, 1)) lua::end(1);

	if (lua::isnoneornil()) {
		std::cout << message("'fltcc.lua' does not return or returns a nil value\n");
		lua::end(1);
	}

	lua::getfield("args");
	if (lua::type() != lua::types::table) {
		std::cout << message("'args' is not a table\n");
		lua::end(1);
	}
	lua::inte len = lua::getlen();
	for (int i = 0; i < len; i++) {
		lua::all arg = lua::raw_geti(i + 1).value();
		if (!std::holds_alternative<lua::str>(arg)) {
			std::cerr << lua::message("Argument " + std::to_string(i + 1) + " is not a string\n");
			lua::end(1);
		}
		args.push_back(std::get<lua::str>(arg));
	}
	lua::pop();
	lua::getfield("conf");
	lua::getfield("min_ver");
	if (!versionToInt(lua::tostring())) {
		std::cerr << message("'min_ver' does not represent an available version\n", 31);
		lua::end(1);
	}
	if (versionToInt(VERSION) < versionToInt(lua::tostring())) {
		std::cerr << message("FLTCC may be outdated; if it is, update it\n", 31);
		lua::end(1);
	}

	lua::pop();
	lua::getfield("message");
	if (!lua::isnoneornil() && lua::isstring()) {
		args.push_back("-m");
		args.push_back(lua::tostring());
	} else if (!lua::isnoneornil() && !lua::isstring()) {
		std::cout << message("'message' is not a string\n", 31);
		lua::end(1);
	}

	lua::pop();
	lua::getfield("quiet");
	if (!lua::isnoneornil() && lua::isboolean() && lua::toboolean()) {
		args.push_back("-q");
	} else if (!lua::isnoneornil() && !lua::isboolean()) {
		std::cout << message("'quiet' is not a boolean\n", 31);
		lua::end(1);
	}
	lua::pop();
	lua::getfield("preserve");
	if (!lua::isnoneornil() && lua::isboolean() && lua::toboolean()) {
		args.push_back("-p");
	} else if (!lua::isnoneornil() && !lua::isboolean()) {
		std::cout << message("'preserve' is not a boolean\n", 31);
		lua::end(1);
	}
	lua::pop();

	lua::close();

	return args;
}
