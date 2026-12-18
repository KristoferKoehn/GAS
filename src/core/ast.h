#pragma once

#include "core/lexer.h"
#include "core/types.h"

#include <memory>
#include <vector>

namespace gas {

enum class ExprKind : uint8_t {
	NUMBER,
	STRING,
	BOOLEAN,
	SYMBOL,
	DICE,
	UNARY,
	BINARY,
	ASSIGNMENT,
	CALL,
	ARRAY,
};

struct Expr {
	ExprKind kind = ExprKind::NUMBER;
	int line = 1;
	int column = 1;
	int depth = 1;

	double number = 0.0;
	bool boolean = false;
	String text; // string literal value, symbol name, or call name
	TokenType op = TokenType::END;
	int64_t dice_count = 0;
	int64_t dice_sides = 0;
	std::vector<std::shared_ptr<Expr>> children;
};

using ExprPtr = std::shared_ptr<Expr>;

struct Program {
	std::vector<ExprPtr> statements;
};

using ProgramPtr = std::shared_ptr<Program>;

ExprPtr make_number_expr(double value, int line, int column);
ExprPtr make_string_expr(const String &value, int line, int column);
ExprPtr make_boolean_expr(bool value, int line, int column);
ExprPtr make_symbol_expr(const String &name, int line, int column);
ExprPtr make_dice_expr(int64_t count, int64_t sides, int line, int column);
ExprPtr make_unary_expr(TokenType op, const ExprPtr &child, int line, int column);
ExprPtr make_binary_expr(TokenType op, const ExprPtr &left, const ExprPtr &right, int line, int column);
ExprPtr make_assignment_expr(const String &name, const ExprPtr &value, int line, int column);
ExprPtr make_call_expr(const String &name, const std::vector<ExprPtr> &args, int line, int column);
ExprPtr make_array_expr(const std::vector<ExprPtr> &elements, int line, int column);

} // namespace gas
