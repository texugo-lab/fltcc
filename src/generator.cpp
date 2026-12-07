#ifndef FLTCC_GENERATOR
#define FLTCC_GENERATOR

#include <sstream>
#include <string>
#include <unordered_map>
#include <variant>

#include "essentials.cpp"
#include "parser.cpp"

class Generator {
   public:
	inline explicit Generator(NodeProg prog) : prog(std::move(prog)) {}

	void gen_term(const NodeTerm* term) {
		struct TermVisitor {
			Generator* gen;
			void	   operator()(const NodeTermN* term_n) const {
				if (term_n->token.type == TokenType::STRING) {
					std::stringstream finalString;
					for (char c : term_n->token.value) {
						std::string str;
						str.push_back(c);
						if (c >= ' ') finalString << str;
						else finalString << "\", " << (int)c << ", \"";
					}
					gen->data << "S" << gen->stringcount << ": db \"" << finalString.str() << "\"\n";
					gen->data << "L" << gen->stringcount << ": equ $-S" << gen->stringcount << "\n";
					gen->command("mov rax, L" + std::to_string(gen->stringcount));
					gen->push("rax");
					gen->command("mov rax, S" + std::to_string(gen->stringcount));
					gen->push("rax");
					gen->stringcount++;
				} else if (term_n->token.type != TokenType::IDENT) {
					gen->command("mov rax, " + term_n->token.value);
					gen->push("rax");
				} else {
					if (!gen->vars.count(term_n->token.value)) {
						std::cerr << message("Identifier not declared: " + term_n->token.value + "\n", 31);
						exit(1);
					}
					auto		variable = gen->vars.at(term_n->token.value);
					std::string offset = "QWORD [rsp + " + std::to_string((gen->stackp - variable.first - 1) * 8) + "]\n";
					gen->push(offset);
					if (gen->vars.find(term_n->token.value) != gen->vars.end()) {
						// auto [rsp, type] = gen->vars.at(gen->vars.find(term_n->token.value) - gen->vars.begin());
					}
				}
			}
		};

		TermVisitor visitor({.gen = this});
		std::visit(visitor, term->var);
	}
	void gen_expr(const NodeExpr* expr) {
		struct ExprVisitor {
			Generator* gen;

			void operator()(const NodeTerm* term) const {
				gen->gen_term(term);
			}
			void operator()(const NodeBinExpr* expr) const {
				gen->gen_expr(expr->lhs);
				gen->gen_expr(expr->rhs);
				gen->pop("rax");
				gen->pop("rbx");
				if (expr->op.value == "+") gen->command("add rax, rbx");
				else if (expr->op.value == "-") gen->command("sub rax, rbx");
				else if (expr->op.value == "*") gen->command("mul rax, rbx");
				else if (expr->op.value == "/") gen->command("div rax, rbx");
				gen->push("rax");
			}
		};

		ExprVisitor visitor({.gen = this});
		std::visit(visitor, expr->var);
	}
	void gen_stmt(const NodeStmt* stmt) {
		struct StmtVisitor {
			Generator* gen;
			void	   operator()(const NodeStmtExit* stmt) const {
				gen->gen_expr(stmt->expr);
				gen->command("mov rax, 60");
				gen->pop("rdi");
				gen->syscall();
			}
			void operator()(const NodeStmtLet* stmt) const {
				if (gen->vars.count(stmt->ident)) {
					std::cout << "Identifier already used: " << stmt->ident << "\n";
					exit(1);
				}

				gen->vars.insert({stmt->ident, {gen->stackp, stmt->type}});
				if (stmt->type > 1 && stmt->type < 10) {
					gen->gen_expr(stmt->expr);
				} else if (stmt->type == Lexer::type::STR) {
				}
			}
			void operator()(const NodeStmtPuts* stmt) const {
				gen->gen_expr(stmt->expr);
				gen->command("mov rax, 1");
				gen->command("mov rdi, 1");
				gen->pop("rsi");
				gen->pop("rdx");
				gen->syscall();
			}
		};

		StmtVisitor visitor({.gen = this});
		std::visit(visitor, stmt->var);
	}
	[[nodiscard]] std::string gen_prog() {
		data << "section .data\n";

		text << "section .text\n"
			 << "print:\n";
		command("mov rax, 1");
		command("mov rdi, 1");
		command("pop rsi");
		command("pop rdx");
		syscall();
		command("ret");

		text
			<< "global _start\n"
			<< "_start:\n";
		command("call main");

		command("");
		command("; added by fltcc compiler");
		command("; auto-leave, so no segfault");
		command("mov rax, 60");
		command("mov rdi, 0");
		syscall();

		text << "main:\n";
		for (const NodeStmt* stmt : prog.stmts) {
			gen_stmt(stmt);
		}

		output << data.str() << "\n"
			   << text.str();
		return output.str();
	}

   private:
	NodeProg														prog;
	std::stringstream												text;
	std::stringstream												data;
	std::stringstream												output;
	size_t															stackp = 0;
	std::unordered_map<std::string, std::pair<size_t, Lexer::type>> vars{};
	size_t															stringcount = 0;
	void															command(std::string s) {
		text << "    " + s + "\n";
	}
	void push(std::string s) {
		command("push " + s);
		stackp++;
	}
	void pop(std::string s) {
		command("pop " + s);
		stackp--;
	}
	void syscall() {
		command("syscall");
	}
};

#endif
