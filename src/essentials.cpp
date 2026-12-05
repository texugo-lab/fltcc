#ifndef FLTCC_ESSENTIALS
#define FLTCC_ESSENTIALS

#include <string>

#define loop while (true)

std::string message(std::string str, int code = 34) {
	std::string mode = "[INFO]:";
	if (code == 31) mode = "[ERROR]:";
	else if (code == 33) mode = "[WARN]:";
	else if (code == 0) mode = "";

	int column = 18;

	std::string returnValue = ("[1;" + std::to_string((code == 0) ? 34 : code) + "m<[1;32mfltcc[1;" + std::to_string((code == 0) ? 34 : code) + "m>[0m [1;" + std::to_string((code == 0) ? 34 : code) + "m" + mode + ((code == 0) ? "" : ("[" + std::to_string(column) + "G")) + "[0m" + str);
	return returnValue;
}

#endif
