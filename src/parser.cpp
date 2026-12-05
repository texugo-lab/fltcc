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
	std::variant<NodeBinExpr*, NodeTermN*> var;
};

struct NodeExpr {
	std::variant<NodeTerm*, NodeBinExpr*> var;
};

struct NodeStmtExit {
	NodeExpr* expr;
};
struct NodeStmtLet {
	Token	  ident;
	NodeExpr* expr{};
};

struct NodeStmt {
	std::variant<NodeStmtExit*, NodeStmtLet*> var;
};

struct NodeProg {
	std::vector<NodeStmt*> stmts;
};

class Parser {
   public:
	explicit Parser(std::vector<Token> toks)
		: tokens(std::move(toks)), m_allocator(1024 * 1024 * 4) {}

	std::optional<NodeTerm*> parse_term() {
		if (std::optional<Token> number = optionalConsume(TokenType::NUMBER)) {
			auto term_num = m_allocator.emplace<NodeTermN>(number.value());
			auto term = m_allocator.emplace<NodeTerm>(term_num);
			return term;
		} else if (std::optional<Token> ident = optionalConsume(TokenType::IDENT)) {
			auto expr_ident = m_allocator.emplace<NodeTermN>(ident.value());
			auto term = m_allocator.emplace<NodeTerm>(expr_ident);
			return term;
		}
		return {};
	}
	std::optional<NodeExpr*> parse_expr(const int min_prec = 0) {
		std::optional<NodeTerm*> term_lhs = parse_term();
		if (!term_lhs.has_value()) return {};
		NodeExpr* expr_lhs = m_allocator.emplace<NodeExpr>(term_lhs.value());

		loop {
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
		if (peek().type == TokenType::KEYWORD && peek().value == "exit") {
			consume();
			NodeStmtExit*			 stmtExit = m_allocator.emplace<NodeStmtExit>();
			std::optional<NodeExpr*> expr = parse_expr();
			if (expr.has_value()) stmtExit->expr = expr.value();
			else {
				std::cerr << message("Invalid Expression\n", 31);
				exit(1);
			}
			NodeStmt* stmt = m_allocator.alloc<NodeStmt>();
			stmt->var = stmtExit;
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

	std::size_t		   g_index = 0;
	std::vector<Token> tokens;
	ArenaAllocator	   m_allocator;
};

#endif
