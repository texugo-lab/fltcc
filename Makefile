CXXFLAGS:=-Wall -Wextra -g -DVERSION='"0.0.0"'
BUILD:=.
PREFIX ?= /usr

fltcc: src/compiler.cpp src/lexer.cpp src/parser.cpp src/config.cpp src/essentials.cpp src/generator.cpp libluacpp/src/lua.cpp libluacpp/src/lualib.hpp
	git submodule update --init
	$(MAKE) -C libluacpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) src/compiler.cpp -c -o src/fltcc.o
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) src/fltcc.o libluacpp/luacpp.o -o fltcc

clean: $(BUILD)/fltcc
	rm -f $(BUILD)/fltcc

install: $(BUILD)/fltcc
	cp $(BUILD)/fltcc $(PREFIX)/bin/fltcc

uninstall: $(PREFIX)/bin/fltcc
	rm $^
