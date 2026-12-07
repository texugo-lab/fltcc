#ifndef FLTCC_PARSER
#define FLTCC_PARSER

#include <cassert>
#include <iostream>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

#include "lexer.cpp"
#include "memory.cpp"

struct NodeExpr;
struct NodeStmt;

struct NodeTermN {
	Token token;
};
struct NodeBinExpr {
	NodeExpr* lhs;
	NodeExpr* rhs;
	Token	  op;
};

struct NodeTerm {
	std::variant<NodeTermN*> var;
};

struct NodeExpr {
	std::variant<NodeTerm*, NodeBinExpr*> var;
};

struct NodeStmtExit {
	NodeExpr* expr;
};
struct NodeStmtPuts {
	NodeExpr* expr;
};
struct NodeStmtLet {
	std::string ident;
	Lexer::type type;
	NodeExpr*	expr{};
};

struct NodeStmt {
	std::variant<NodeStmtExit*, NodeStmtLet*, NodeStmtPuts*> var;
};

struct NodeProg {
	std::vector<NodeStmt*> stmts;
};

class Parser {
   public:
	explicit Parser(std::vector<Token> toks)
		: tokens(std::move(toks)), m_allocator(1024 * 1024 * 4) {}

	std::optional<NodeTerm*> parse_term() {
		if (std::optional<Token> token = optionalConsume(TokenType::NUMBER)) {
			auto term_num = m_allocator.emplace<NodeTermN>(token.value());
			auto term = m_allocator.emplace<NodeTerm>(term_num);
			return term;
		} else if (std::optional<Token> token = optionalConsume(TokenType::IDENT)) {
			auto expr_ident = m_allocator.emplace<NodeTermN>(token.value());
			auto term = m_allocator.emplace<NodeTerm>(expr_ident);
			return term;
		} else if (std::optional<Token> token = optionalConsume(TokenType::STRING)) {
			auto expr_ident = m_allocator.emplace<NodeTermN>(token.value());
			auto term = m_allocator.emplace<NodeTerm>(expr_ident);
			return term;
		}
		return {};
	}
	std::optional<NodeExpr*> parse_expr(const int min_prec = 0) {
		std::optional<NodeTerm*> term_lhs = parse_term();
		if (std::get<NodeTermN*>(term_lhs.value()->var)->token.type == TokenType::STRING) {
			NodeExpr* expr = m_allocator.emplace<NodeExpr>(term_lhs.value());
			return expr;
		}
		if (!term_lhs.has_value()) return {};
		NodeExpr* expr_lhs = m_allocator.emplace<NodeExpr>(term_lhs.value());

		while (true) {
			std::optional<Token> token = peek();
			auto [l_prec, r_prec] = bp(token.value().value);
			if (token.has_value()) {
				if (!l_prec || l_prec < min_prec) break;
			} else break;
			Token					 op = consume();
			std::optional<NodeExpr*> expr_rhs = parse_expr(r_prec);
			if (!expr_rhs.has_value()) {
				std::cout << message("Expected expression\n", 31);
				exit(1);
			}
			NodeBinExpr* expr = m_allocator.emplace<NodeBinExpr>();
			NodeExpr*	 expr_lhs2 = m_allocator.emplace<NodeExpr>();
			if (op.value == "+" || op.value == "*" || op.value == "/" || op.value == "-") {
				expr_lhs2->var = expr_lhs->var;
				NodeBinExpr* binExpr = m_allocator.emplace<NodeBinExpr>(expr_lhs2, expr_rhs.value(), op);
				expr = binExpr;
			} else {
				assert(false);
			}
			expr_lhs->var = expr;
		}

		return expr_lhs;
	}

	std::optional<NodeStmt*> parse_stmt() {
		if (peek().type == TokenType::KEYWORD && peek().value == "exit$") {
			consume();
			if (peek().type != TokenType::PAREN || peek().value != "(") {
				std::cerr << message("Expected '('\n", 31);
				exit(1);
			}
			consume();
			NodeStmtExit*			 stmtExit = m_allocator.emplace<NodeStmtExit>();
			std::optional<NodeExpr*> expr = parse_expr();
			if (!expr.has_value()) {
				std::cerr << message("Invalid Expression\n", 31);
				exit(1);
			}
			if (peek().type != TokenType::PAREN || peek().value != ")") {
				std::cerr << message("Expected ')'\n", 31);
				exit(1);
			}
			consume();
			stmtExit->expr = expr.value();
			NodeStmt* stmt = m_allocator.alloc<NodeStmt>();
			stmt->var = stmtExit;
			return stmt;
		} else if (peek().type == TokenType::KEYWORD && peek().value == "puts$") {
			consume();
			if (peek().type != TokenType::PAREN || peek().value != "(") {
				std::cerr << message("Expected '('\n", 31);
				exit(1);
			}
			consume();
			NodeStmtPuts*			 stmtExit = m_allocator.emplace<NodeStmtPuts>();
			std::optional<NodeExpr*> expr = parse_expr();
			if (!expr.has_value()) {
				std::cerr << message("Invalid Expression\n", 31);
				exit(1);
			}
			if (peek().type != TokenType::PAREN || peek().value != ")") {
				std::cerr << message("Expected ')'\n", 31);
				exit(1);
			}
			consume();
			stmtExit->expr = expr.value();
			NodeStmt* stmt = m_allocator.alloc<NodeStmt>();
			stmt->var = stmtExit;
			return stmt;
		} else if (peek().type == TokenType::KEYWORD && peek().value == "let") {
			consume();
			NodeStmtLet* stmtLet = m_allocator.emplace<NodeStmtLet>();
			expect(TokenType::IDENT, message("Expected identifier", 31));
			std::string ident = consume().value;
			stmtLet->ident = ident;
			expect(TokenType::OPERATOR, message("Expected ': [3mtype[24m ='", 31));
			if (peek().value != ":") {
				std::cerr << message("Expected ': [3mtype[24m ='\n", 31);
				exit(1);
			}
			consume();
			if (peek(0).type == TokenType::TYPE) stmtLet->type = (Lexer::type)(std::find(types.begin(), types.end(), consume().value) - types.begin());
			else if (peek(1).type == TokenType::NUMBER) stmtLet->type = Lexer::type::I32;
			else if (peek(1).type == TokenType::STRING) stmtLet->type = Lexer::type::STR;
			else {
				std::cerr << message("Could not determine type of " + stmtLet->ident + ", defaulting to i32\n", 31);
				stmtLet->type = Lexer::type::I32;
			}

			if (peek().value != "=") {
				std::cerr << message("Expected ': [3mtype[24m ='\n", 31);
				exit(1);
			}
			consume();
			std::optional<NodeExpr*> expr = parse_expr();
			if (!expr.has_value()) {
				std::cerr << message("Invalid Expression\n", 31);
				exit(1);
			}
			stmtLet->expr = expr.value();
			NodeStmt* stmt = m_allocator.alloc<NodeStmt>();
			stmt->var = stmtLet;
			return stmt;
		}
		return {};
	}

	std::optional<NodeProg> parse() {
		NodeProg prog;
		while (peek().type != TokenType::_EOF) {
			auto stmt = parse_stmt();
			if (stmt.has_value()) prog.stmts.push_back(stmt.value());
			else {
				std::cerr << message("Invalid Statement\n", 31);
				exit(1);
			}
		}
		return prog;
	}

   private:
	std::pair<int, int> bp(std::string value) {
		if (value == "+" || value == "-") return {1, 2};
		if (value == "*" || value == "/") return {3, 4};
		if (value == "//" || value == "**") return {6, 5};
		return {0, 0};
	}

	Token peek(std::size_t offset = 0) {
		if (g_index + offset >= tokens.size()) return {.type = TokenType::_EOF, .value = ""};
		return tokens.at(g_index + offset);
	}
	Token consume() {
		return tokens.at(g_index++);
	}
	std::optional<Token> optionalConsume(const TokenType type) {
		if (peek().type == type) {
			return consume();
		}
		return {};
	}
	void expect(TokenType type, std::string msg) {
		if (peek().type != type) {
			std::cout << msg << "\n";
			exit(1);
		}
	}

	std::size_t		   g_index = 0;
	std::vector<Token> tokens;
	ArenaAllocator	   m_allocator;
};

#endif
