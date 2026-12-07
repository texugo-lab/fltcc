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
#include <variant>
#include <vector>

std::string				 getFileContents(std::ifstream file);
bool					 replace(std::string& str, const std::string& from, const std::string& to);
int						 versionToInt(std::string version);
void					 exec(const char* cmd);
void					 run(std::vector<std::string> argv, bool script = false);
std::vector<std::string> parseLua(std::vector<std::string> argv = {});
bool					 quiet = false;

#ifndef VERSION
#define VERSION "0.0.0"
#endif

std::vector<std::string> arguments = {
	"-h",
	"-v",
	"-o",
	"-i",
	"-b",
	"build",
	"-s",
	"-c",
	"-m",
	"-q",
	"-p",
	"-Q",
	"-r",
	"run",
};

#define ARGS_HELP argument == arguments.at(0)
#define ARGS_VERSION argument == arguments.at(1)
#define ARGS_OUTPUT argument == arguments.at(2)
#define ARGS_INPUT argument == arguments.at(3)
#define ARGS_SCRIPT argument == arguments.at(4) || argument == arguments.at(5)
#define ARGS_ASSEMBLE argument == arguments.at(6)
#define ARGS_COMPILE argument == arguments.at(7)
#define ARGS_MESSAGE argument == arguments.at(8)
#define ARGS_QUIET argument == arguments.at(9)
#define ARGS_PRESERVE argument == arguments.at(10)
#define ARGS_TRUEQUIET argument == arguments.at(11)
#define ARGS_RUN argument == arguments.at(12) || argument == arguments.at(13)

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
		std::cout << message("Use " + std::string(argv[0]) + " -h for help");
		exit(1);
	}

	homeFolder = std::string(homedir);

	std::vector<std::string> args(argv + 1, argv + argc);

	run(args);
	return 0;
}

void run(std::vector<std::string> argv, bool script) {
	bool					 actualQuiet{false};
	bool					 preserve{false};
	bool					 execute{false};
	outputMode				 mode{outputMode::FULL};
	std::string				 outputFile{"a.out"};
	std::string				 inputFile;
	std::string				 workingMessage;
	std::vector<std::string> args;
	if (std::filesystem::exists(homeFolder + "/.config/fltcc/config.lua")) {
		for (auto [name, arg] : getConfig(homeFolder)) {
			if (name == "message") {
				args.push_back("-m");
				args.push_back(std::get<std::string>(arg));
			} else if (name == "quiet") {
				if (!std::holds_alternative<lua::str>(arg)) std::cerr << message("'quiet'(config.lua) is not a string\n", 31);
				if (std::get<lua::str>(arg) == "none")
					;
				else if (std::get<lua::str>(arg) == "partial") args.push_back("-q");
				else if (std::get<lua::str>(arg) == "all") args.push_back("-Q");
				else std::cerr << message("'quiet'(config.lua) is not a valid string(can be [1;34m'all'[0m, [1;34m'partial'[0m, [0mor [1;34m'none'[0m)\n", 31);
			}
		}
	} else {
		exec("mkdir -p ~/.config");
		exec("mkdir -p ~/.config/fltcc");

		std::ofstream configFile(homeFolder + "/.config/fltcc/config.lua");
		configFile << "-- GLOBALS:\n"
				   << "--    'FLTCC_VERSION': the current fltcc version\n"
				   << "local config = {\n"
				   << "  -- message = \"fltcc v\" .. FLTCC_VERSION, -- The text that will be displayed after running fltcc\n"
				   << "  -- quiet = 'none', -- In both 'all' and 'partial', the system messages will not be displayed\n"
				   << "  -- -- In 'all', no messages(except for errors) will be displayed\n"
				   << "}\n"
				   << "\n"
				   << "return config";
		configFile.close();
	}
	for (std::string arg : argv) args.push_back(arg);

	for (size_t i{0}; i < args.size(); i++) {
		std::string argument{args.at(i)};

		if (ARGS_HELP) {
			std::cout << ""
						 "[0;34m⠀⠀⠀⠀[0;31m⠀       ⠀⠀⠀⠀[0;34m⠀⠀⠀ [0m\n"
						 "[0;34m⠀  ⠀[0;31m⠀⠀⠀⠀⠀⢰⡇⠀⠀⠀⠀⠀[0;34m⠀   [0m\n"
						 "[0;34m⢀⡶  [0;31m⠀⠀⠀⠀⠀⣼⣷⠀⠀⠀⠀⠀[0;34m⠀ ⢶⡀[0m\n"
						 "[0;34m⠈⢷⡀⠀[0;31m⠀⠀⠀⠀⢀⣿⣿⡀⠀⠀⠀⠀[0;34m⠀⢀⡾⠁[0m\n"
						 "[0;34m⠀⠈⢷⡀[0;31m ⠀ ⣠⣾⣿⣿⣷⣄ ⠀ [0;34m⢀⡾⠁ [0m\n"
						 "[0;34m⠀⠀⠈⢷⡀[0;31m⠴⠟⠛⠉⠉⠉⠉⠛⠻⠦[0;34m⢀⡾⠁⠀⠀[0m\n"
						 "[0;34m⠀⠀⠀⠈⢷⡀[0;31m⠀⠀⠀⠀⠀⠀⠀⠀[0;34m⢀⡾⠁⠀⠀⠀[0m\n"
						 "[0;34m⠀⠀⠀⠀⠈[0;34m⠛⠛⠛⠛⠛⠛⠛⠛⠛⠛[0;34m⠁⠀⠀⠀⠀[0m\n"
						 "[1;34m     ⡯⠁⣇⡀⢹⠁⣏⡁⣏⡁\n"
						 "[22;3;30m(FLoaT Code Compiler)[0m\n\n"
						 "[1;31mfltcc [22;3;34m<INPUT-FILES> <OPTIONS>[0m -o [3;34m<OUTPUT_FILE>[0m\n\n"
						 "[1;34mOPTIONS:[0m\n"
						 "   [1;31m-i [22;3;34m<INPUT-FILE>[0m adds a new input file\n"
						 "   [1;31m-q             [0m doesn't print system messages\n"
						 "   [1;31m-Q             [0m doesn't print any messages that aren't errors\n"
						 "   [1;31m-p             [0m doesn't destroy the .fltcc directory\n"
						 "   [1;31m-b | build     [0m build the config in 'fltcc.lua'\n"
						 "   [1;31m-r | run       [0m build the config in 'fltcc.lua' and runs the executable\n"
						 "   [1;31m-s             [0m doesn't assemble\n"
						 "   [1;31m-c             [0m doesn't compile\n\n"
						 "   [1;31m-h             [0m print this help message\n"
						 "   [1;31m-v             [0m print the fltcc version\n\n"
						 "\n";
			exit(0);
		} else if (ARGS_VERSION) {
			std::cout << VERSION << "\n";
			exit(0);
		}

		else if (ARGS_OUTPUT) outputFile = args.at(i++ + 1);
		else if (ARGS_INPUT) inputFile = args.at(i++ + 1);
		else if (ARGS_SCRIPT && !script) run(parseLua(args), true);
		else if (ARGS_SCRIPT && script) {
			std::cerr << message("Cannot run in script mode from 'fltcc.lua'\n", 31);
			exit(1);
		} else if (ARGS_ASSEMBLE) mode = outputMode::NOASSEMBLE;
		else if (ARGS_COMPILE) mode = outputMode::NOLINK;
		else if (ARGS_MESSAGE) workingMessage = args.at(i++ + 1);
		else if (ARGS_QUIET) quiet = true;
		else if (ARGS_PRESERVE) preserve = true;
		else if (ARGS_TRUEQUIET) {
			actualQuiet = true;
			quiet = true;
		} else if (ARGS_RUN) {
			execute = true;
			if (script == false) run(parseLua(args), true);
		} else inputFile = argument;
	}
	if (!workingMessage.empty() && !actualQuiet) std::cout << message("[0;34m󰫤 [0m" + workingMessage + "\n", 0);

	exec("mkdir -p .fltcc");
	std::string asmFileName{".fltcc/" + inputFile + ".asm"};
	std::string objFileName{".fltcc/" + inputFile + ".o"};
	if (mode == outputMode::NOASSEMBLE) asmFileName = outputFile;
	if (mode == outputMode::NOLINK) objFileName = outputFile;

	if (!std::filesystem::exists(inputFile)) {
		std::cerr << message("File not found: '[0;31m" + inputFile + "[0m'\n", 31);
		exit(1);
	}
	std::string				fileContents{getFileContents(std::ifstream(inputFile))};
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
		if (execute == true) exec(("./" + outputFile).c_str());
	}
	if (preserve == false) exec("rm -rf .fltcc");

	exit(0);
}

// Parsing and getting the arguments from lua
std::vector<std::string> parseLua(std::vector<std::string> argv) {
	std::vector<std::string> args;

	for (std::string argument : argv)
		if (!(ARGS_SCRIPT)) args.push_back(argument);

	lua::L = lua::newstate();
	lua::setGlobal("FLTCC_VERSION", VERSION);

	if (!lua::run(DEFAULT_FILE, 1)) lua::end(1);

	if (lua::isnoneornil()) {
		std::cout << message("'fltcc.lua' does not return or returns a nil value\n", 31);
		lua::end(1);
	}

	lua::getfield("args");
	if (lua::type() != "table") {
		std::cout << message("'args' is not a table\n", 31);
		lua::end(1);
	}
	lua::inte len = lua::getlen();
	for (int i = 0; i < len; i++) {
		lua::all arg = lua::r_geti(i + 1).value();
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
	if (!lua::isnoneornil() && lua::isstring()) {
		if (lua::tostring() == "partial") args.push_back("-q");
		else if (lua::tostring() == "all") args.push_back("-Q");
		else if (lua::tostring() == "none")
			;
		else {
			std::cerr << message("'quiet' is not a valid string(can be [1;34m'all'[0m, [1;34m'partial'[0m, [0mor [1;34m'none'[0m)\n", 31);
			exit(1);
		}
	} else if (!lua::isnoneornil() && !lua::isstring()) {
		std::cout << message("'quiet' is not a string\n", 31);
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

// Source - https://stackoverflow.com/a/3418285 ------------------------------------------------------------------------------------------------- //
bool replace(std::string& str, const std::string& from, const std::string& to) {
	size_t start_pos = str.find(from);
	if (start_pos == std::string::npos) return false;
	str.replace(start_pos, from.length(), to);
	return true;
}
// ---------------------------------------------------------------------------------------------------------------------------------------------- //

std::string getFileContents(std::ifstream file) {
	std::string fileContents;
	std::string str;
	while (std::getline(file, str)) {
		fileContents += str;
		fileContents.push_back('\n');
	}
	return fileContents;
}

void exec(const char* cmd) {
	if (!quiet) std::cout << "[1;30;3m" << cmd << "[0m" << "\n";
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
