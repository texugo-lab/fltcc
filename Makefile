CXXFLAGS:=-Wall -Wextra -g -DVERSION='"0.0.0"'
BUILD:=.
PREFIX ?= /usr

fltcc: src/compiler.cpp src/lexer.cpp src/parser.cpp src/config.cpp src/essentials.cpp src/memory.cpp libluacpp/src/lua.cpp libluacpp/src/lualib.hpp
	git submodule update --init
	$(MAKE) -C libluacpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) src/compiler.cpp -c -o src/fltcc.o
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) src/fltcc.o -L./libluacpp -lluacpp -o fltcc

clean: $(BUILD)/fltcc
	rm -f $(BUILD)/fltcc

install: $(BUILD)/fltcc
	cp $(BUILD)/fltcc $(PREFIX)/bin/fltcc

uninstall: $(PREFIX)/bin/fltcc
	rm $^

lib: src/libluacpp.a src/lua.hpp
	cp src/libluacpp.a     $(PREFIX)/lib/libluacpp.a
	cp src/libs/lualib.hpp $(PREFIX)/include/c++/15/lua
	cp lua/*.h             $(PREFIX)/include/
