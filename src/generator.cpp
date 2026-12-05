#ifndef FLTCC_GENERATOR
#define FLTCC_GENERATOR

#include <sstream>
#include <variant>

#include "parser.cpp"

class Generator {
   public:
	inline explicit Generator(NodeProg prog) : prog(std::move(prog)) {}

	void gen_term(const NodeTerm* term) {
		struct TermVisitor {
			Generator* gen;
			void	   operator()(const NodeTermN* term_n) const {
				gen->command("mov rax, " + term_n->token.value);
				gen->command("push rax");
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
				gen->command("syscall");
			}
		};

		StmtVisitor visitor({.gen = this});
		std::visit(visitor, stmt->var);
	}
	[[nodiscard]] std::string gen_prog() {
		output << "section .text\n"
			   << "global _start\n"
			   << "_start:\n";
		command("call main");

		command("");
		command("; added by fltcc compiler");
		command("; auto-leave, so no segfault");
		command("mov rax, 60");
		command("mov rdi, 0");
		command("syscall");

		output << "main:\n";
		for (const NodeStmt* stmt : prog.stmts) {
			gen_stmt(stmt);
		}

		return output.str();
	}

   private:
	NodeProg		  prog;
	std::stringstream output;
	size_t			  stackp = 0;

	void command(std::string s) {
		output << "    " + s + "\n";
	}
	void push(std::string s) {
		command("push " + s);
		stackp++;
	}
	void pop(std::string s) {
		command("pop " + s);
		stackp--;
	}
};

#endif
