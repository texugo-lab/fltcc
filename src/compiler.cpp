// CUSTOM
#include "../libluacpp/src/lualib.hpp"
#include "config.cpp"
#include "essentials.cpp"
#include "lexer.cpp"
#include "parser.cpp"

// STDLIB
#include <array>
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

// Source - https://stackoverflow.com/a/3418285 ------------------------------------------------------------------------------------------------- //
bool replace(std::string& str, const std::string& from, const std::string& to) {
	size_t start_pos = str.find(from);
	if (start_pos == std::string::npos) return false;
	str.replace(start_pos, from.length(), to);
	return true;
}
// ---------------------------------------------------------------------------------------------------------------------------------------------- //

// Source - https://stackoverflow.com/a/478960 -------------------------------------------------------------------------------------------------- //
// Was a little bit modified for the use in this program
std::string exec(const char* cmd) {
	std::array<char, 128>					 buffer;
	std::string								 result;
	std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd, "r"), pclose);
	if (!pipe) throw std::runtime_error("popen() failed!");
	while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe.get()) != nullptr) result += buffer.data();
	return result;
}
// ---------------------------------------------------------------------------------------------------------------------------------------------- //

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

#define ICON                                          \
	"\n"                                              \
	"[0;31m      [0;34m      |        [0;31m   \n" \
	"[0;31m  @   [0;34m     ,#,       [0;31m @ \n" \
	"[0;31m @    [0;34m     ###       [0;31m  @\n" \
	"[0;31m  @   [0;34m   ,#####,     [0;31m @ \n" \
	"[0;31m   @  [0;34m ,/#######\\,  [0;31m @ \n" \
	"[0;31m    @[0;34m ###\"'   '\"### [0;31m@ \n" \
	"[0;31m     @[0;34m            [0;31m @    \n" \
	"[0;31m      @[0;31m@@@@@@@@@@@[0;31m@     \n"

#define HELP                                                                    \
	ICON "[0;34m          fltcc\n"                                             \
		 "[0;30m  (FLoaT Code Compiler)[0m\n\n"                               \
		 "fltcc [0;33m<INPUT_FILES> <OPTIONS>[0m -o [0;33m<OUTPUT_FILE>\n\n" \
		 "[0;32mOPTIONS:[0m\n"                                                \
		 "   [0;33m-q  [0m doesn't print messages\n"                          \
		 "   [0;33m-b  [0m build the config in 'fltcc.lua'\n"                 \
		 "   [0;33m-s  [0m doesn't assemble\n"                                \
		 "   [0;33m-c  [0m doesn't compile\n\n"                               \
		 "   [0;33m-h  [0m print this help message\n"                         \
		 "   [0;33m-v  [0m print the fltcc version\n\n"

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

#define DEFAULT_FILE "fltcc.lua"

enum outputMode {
	FULL = 0,
	NOASSEMBLE,
	NOLINK,
};

int main(int argc, char** argv) {
	if (argc == 1) {
		std::cout << HELP << "\n";
		exit(1);
	}
	std::vector<std::string> args(argv + 1, argv + argc);

	run(args);
	return 0;
}
void run(std::vector<std::string> argv) {
	bool					 quiet = false;
	outputMode				 mode = outputMode::FULL;
	std::string				 outputFile = "a.out";
	std::vector<std::string> inputFiles;
	std::string				 workingMessage;
	std::string				 homeFolder = exec("echo -n $HOME");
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
	for (size_t i = 0; i < argv.size(); i++) {
		std::string argument = argv.at(i);

		if (ARGS_HELP) std::cout << "" VERSION "\n";
		else if (ARGS_VERSION) std::cout << HELP << "\n";
		else if (ARGS_OUTPUT) {
			outputFile = argv.at(i + 1);
			i++;
		} else if (ARGS_INPUT) {
			inputFiles.push_back(argv.at(i + 1));
			i++;
		}

		else if (ARGS_SCRIPT) {
			lua::L = lua::newstate();
			lua::setGlobal("FLTCC_VERSION", VERSION);

			if (!lua::run(DEFAULT_FILE, 1)) lua::end(1);

			if (lua::isnoneornil()) {
				std::cout << lua::message("'fltcc.lua' does not return or returns a nil value\n");
				lua::end(1);
			}

			lua::getfield("args");
			std::vector<std::pair<lua::all, lua::str>> array = lua::toarray();
			for (size_t i = 0; i < array.size(); i++) {
				std::pair<lua::all, lua::str> arg = array.at(i);
				if (arg.second != "string") {
					std::cerr << lua::message("Argument " + std::to_string(i + 1) + " is not a string\n");
					lua::end(1);
				}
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

			lua::close();

			run(args);
			exit(0);
		}

		else if (ARGS_ASSEMBLE) {
			mode = outputMode::NOASSEMBLE;
		} else if (ARGS_COMPILE) {
			mode = outputMode::NOLINK;
		}

		else if (ARGS_MESSAGE) {
			workingMessage = argv.at(i + 1);
			i++;
		}

		else if (ARGS_QUIET) {
			quiet = true;
		}

		else {
			if (std::filesystem::exists(argument)) {
				inputFiles.push_back(argument);
			} else {
				std::cerr << message("File not found: '[0;31m" + argument + "[0m'\n", 31);
				exit(1);
			}
		}
	}
	if (!workingMessage.empty() && !quiet) std::cout << message("[0;32m󰫤 [0m" + workingMessage + "\n", 0);
	for (std::string f : inputFiles) {
		std::string				fileContents = getFileContents(std::ifstream(f));
		Lexer					lexer(std::move(fileContents));
		std::vector<Token>		tokens = lexer.tokenize();
		Parser					parser(std::move(tokens));
		std::optional<NodeProg> parsed = parser.parse();
	}

	if (mode != outputMode::FULL && inputFiles.size() > 1) std::cout << message("Linker not going to be used\n", 33);

	if (mode == outputMode::FULL) {
	} else if (mode == outputMode::NOASSEMBLE) {
	} else if (mode == outputMode::NOLINK) {
	}
}
