#ifndef FLTCC_CONFIG
#define FLTCC_CONFIG

#ifndef VERSION
#define VERSION "0.0.0"
#endif

#include <lua.h>

#include <iostream>
#include <string>
#include <tuple>
#include <vector>

#include "../libluacpp/src/lualib.hpp"

namespace lua {
extern std::string message(std::string message, int code = 31);
}  // namespace lua

std::vector<std::tuple<std::string, lua::all>> getConfig(std::string homeFolder) {
	std::vector<std::tuple<std::string, lua::all>> config;

	lua::L = lua::newstate();
	lua::setGlobal("FLTCC_VERSION", VERSION);
	if (!lua::run(homeFolder + "/.config/fltcc/config.lua", 1)) lua::end(1);

	if (lua::isnoneornil()) {
		std::cout << lua::message("File " + homeFolder + "'/.config/fltcc/config.lua' does not return or returns a nil value\n");
		lua::end(1);
	}

	lua::getfield("working_message");
	if (!lua::isnoneornil() && lua::isstring()) config.push_back({"working_message", lua::tostring()});
	lua::pop();
	lua::getfield("quiet");
	if (!lua::isnoneornil() && lua::isboolean()) config.push_back({"quiet", lua::toboolean()});
	lua::pop();

	lua::pop();
	lua::close();

	return config;
}

#endif
