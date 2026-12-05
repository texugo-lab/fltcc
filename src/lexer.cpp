#ifndef FLTCC_LEXER
#define FLTCC_LEXER

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <iostream>
#include <string>
#include <vector>

#include "essentials.cpp"

typedef enum TokenType {
	NUMBER = 0,
	OPERATOR,
	IDENT,
	KEYWORD,
	TYPE,
	MOD,
	SEMI,

	_EOF,
} TokenType;
typedef struct Token {
	TokenType	type;
	std::string value;
} Token;

class Lexer {
   public:
	explicit Lexer(std::string src)
		: fileContents(std::move(src)) {}

	std::vector<Token> tokenize() {
		std::vector<Token> tokens;

		std::string buffer;

		while (peek()) {
			if (std::isdigit(peek())) {
				buffer.push_back(consume());
				while (peek() && std::isdigit(peek())) {
					buffer.push_back(consume());
				}
				tokens.push_back({
					.type = TokenType::NUMBER,
					.value = buffer,
				});
				buffer.clear();
			} else if (isalnum(peek())) {
				buffer.push_back(consume());
				while (peek() && isalnum(peek())) {
					buffer.push_back(consume());
				}
				TokenType type = TokenType::IDENT;
				if (std::find(keywords.begin(), keywords.end(), buffer) != keywords.end()) type = TokenType::KEYWORD;
				else if (std::find(types.begin(), types.end(), buffer) != types.end()) type = TokenType::TYPE;
				else if (std::find(typeModifiers.begin(), typeModifiers.end(), buffer) != typeModifiers.end()) type = TokenType::MOD;
				tokens.push_back({
					.type = type,
					.value = buffer,
				});
				buffer.clear();
			} else if (
				(peek() == '=' && peek(1) == '=') ||
				(peek() == '/' && (peek(1) == '/' || peek(1) == '=')) ||
				(peek() == '-' && (peek(1) == '-' || peek(1) == '=')) ||
				(peek() == '+' && (peek(1) == '+' || peek(1) == '=')) ||
				(peek() == '*' && (peek(1) == '*' || peek(1) == '='))) {
				buffer.push_back(consume());
				buffer.push_back(consume());
				tokens.push_back({
					.type = TokenType::OPERATOR,
					.value = buffer,
				});
				buffer.clear();
			} else if (peek() == '*' || peek() == '+' || peek() == '-' || peek() == '/' || peek() == '=' || peek() == ':') {
				buffer.push_back(consume());
				tokens.push_back({
					.type = TokenType::OPERATOR,
					.value = buffer,
				});
				buffer.clear();
			}

			else if (peek() == ';') {
				buffer.push_back(consume());
				tokens.push_back({
					.type = TokenType::SEMI,
					.value = buffer,
				});
				buffer.clear();
			} else if (std::isspace(peek())) {
				consume();
			}

			else {
				std::cerr << message("Invalid Token: " + std::string().assign(1, peek()) + "\n", 31);
				exit(1);
			}
		}

		return tokens;
	}

   private:
	char peek(std::size_t offset = 0) {
		if (g_index + offset >= fileContents.length()) return 0;
		return fileContents.at(g_index + offset);
	}
	char consume() {
		return fileContents.at(g_index++);
	}
	std::size_t g_index = 0;
	std::string fileContents;

	std::vector<std::string> keywords = {
		"let",
		"fn",
		"const",
		"exit",
	};
	std::vector<std::string> types = {
		"char",
		"int",
		"i8",
		"i16",
		"i32",
		"i64",
		"u8",
		"u16",
		"u32",
		"u64",
	};
	std::vector<std::string> typeModifiers = {
		"unsigned",
		"signed",
		"long",
	};

	bool isalnum(char c) {
		return (std::isalnum(c) || c == '_');
	}
};

#endif
