#include "core/ast.h"

namespace gas {

namespace {

int depth_of(const std::vector<ExprPtr> &children) {
	int deepest = 0;
	for (const ExprPtr &child : children) {
		if (child && child->depth > deepest) {
			deepest = child->depth;
		}
	}
	return deepest + 1;
}

ExprPtr make_leaf(ExprKind kind, int line, int column) {
	ExprPtr expr = std::make_shared<Expr>();
	expr->kind = kind;
	expr->line = line;
	expr->column = column;
	expr->depth = 1;
	return expr;
}

} // namespace

ExprPtr make_number_expr(double value, int line, int column) {
	ExprPtr expr = make_leaf(ExprKind::NUMBER, line, column);
	expr->number = value;
	return expr;
}

ExprPtr make_string_expr(const String &value, int line, int column) {
	ExprPtr expr = make_leaf(ExprKind::STRING, line, column);
	expr->text = value;
	return expr;
}

ExprPtr make_boolean_expr(bool value, int line, int column) {
	ExprPtr expr = make_leaf(ExprKind::BOOLEAN, line, column);
	expr->boolean = value;
	return expr;
}

ExprPtr make_symbol_expr(const String &name, int line, int column) {
	ExprPtr expr = make_leaf(ExprKind::SYMBOL, line, column);
	expr->text = name;
	return expr;
}

ExprPtr make_dice_expr(int64_t count, int64_t sides, int line, int column) {
	ExprPtr expr = make_leaf(ExprKind::DICE, line, column);
	expr->dice_count = count;
	expr->dice_sides = sides;
	return expr;
}

ExprPtr make_unary_expr(TokenType op, const ExprPtr &child, int line, int column) {
	ExprPtr expr = make_leaf(ExprKind::UNARY, line, column);
	expr->op = op;
	expr->children.push_back(child);
	expr->depth = depth_of(expr->children);
	return expr;
}

ExprPtr make_binary_expr(TokenType op, const ExprPtr &left, const ExprPtr &right, int line, int column) {
	ExprPtr expr = make_leaf(ExprKind::BINARY, line, column);
	expr->op = op;
	expr->children.push_back(left);
	expr->children.push_back(right);
	expr->depth = depth_of(expr->children);
	return expr;
}

ExprPtr make_assignment_expr(const String &name, const ExprPtr &value, int line, int column) {
	ExprPtr expr = make_leaf(ExprKind::ASSIGNMENT, line, column);
	expr->text = name;
	expr->children.push_back(value);
	expr->depth = depth_of(expr->children);
	return expr;
}

ExprPtr make_call_expr(const String &name, const std::vector<ExprPtr> &args, int line, int column) {
	ExprPtr expr = make_leaf(ExprKind::CALL, line, column);
	expr->text = name;
	expr->children = args;
	expr->depth = depth_of(expr->children);
	return expr;
}

ExprPtr make_array_expr(const std::vector<ExprPtr> &elements, int line, int column) {
	ExprPtr expr = make_leaf(ExprKind::ARRAY, line, column);
	expr->children = elements;
	expr->depth = depth_of(expr->children);
	return expr;
}

} // namespace gas
