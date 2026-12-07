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
	STRING,
	TYPE,
	MOD,
	SEMI,
	PAREN,

	_EOF,
} TokenType;
typedef struct Token {
	TokenType	type;
	std::string value;
} Token;

std::vector<std::string> keywords = {
	"let",
	"fn",
	"const",
	"exit$",
	"puts$",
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
	"str",
};
std::vector<std::string> typeModifiers = {
	"unsigned",
	"signed",
	"long",
};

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
			} else if (peek() == '"') {
				consume();
				while (peek() != '"') {
					if (peek() == '\\') {
						consume();
						switch (peek()) {
							case '\\':
								buffer.push_back(0x5c);
								break;
							case 'n':
								buffer.push_back(0xa);
								break;
							case 't':
								buffer.push_back(0x9);
								break;
							case 'r':
								buffer.push_back(0xd);
								break;
							case 'e':
								buffer.push_back(0x1b);
								break;
							case 'v':
								buffer.push_back(0xb);
								break;
							default:
								buffer.push_back(peek());
								break;
						}
						consume();
					} else buffer.push_back(consume());
				}
				if (peek() == '"') {
					consume();
					tokens.push_back({
						.type = TokenType::STRING,
						.value = buffer,
					});
					buffer.clear();
				}
			} else if (peek() == '(' || peek() == ')') {
				buffer.push_back(consume());
				tokens.push_back({
					.type = TokenType::PAREN,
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

	enum type {
		CHAR,
		INT,
		I8,
		I16,
		I32,
		I64,
		U8,
		U16,
		U32,
		U64,
		STR,
	};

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

	bool isalnum(char c) {
		return (std::isalnum(c) || c == '_' || c == '$');
	}
};

#endif
