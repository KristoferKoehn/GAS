#include "core/evaluator.h"

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/core/method_bind.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace gas {

namespace {

double as_double(const Variant &value) {
	if (value.get_type() == Variant::INT) {
		return static_cast<double>(static_cast<int64_t>(value));
	}
	return static_cast<double>(value);
}

bool is_truthy(const Variant &value) {
	switch (value.get_type()) {
		case Variant::NIL:
			return false;
		case Variant::BOOL:
			return static_cast<bool>(value);
		case Variant::INT:
			return static_cast<int64_t>(value) != 0;
		case Variant::FLOAT:
			return static_cast<double>(value) != 0.0;
		case Variant::STRING: {
			const String text = value;
			return !text.is_empty();
		}
		case Variant::ARRAY: {
			const Array array = value;
			return array.size() > 0;
		}
		case Variant::DICTIONARY: {
			const Dictionary dictionary = value;
			return dictionary.size() > 0;
		}
		default:
			return true;
	}
}

bool deep_equal(const Variant &left, const Variant &right, int depth = 0) {
	if (is_number(left) && is_number(right)) {
		return as_double(left) == as_double(right);
	}
	if (left.get_type() != right.get_type()) {
		return false;
	}
	switch (left.get_type()) {
		case Variant::NIL:
			return true;
		case Variant::ARRAY: {
			if (depth > 64) {
				return false;
			}
			const Array a = left;
			const Array b = right;
			if (a.size() != b.size()) {
				return false;
			}
			for (int64_t i = 0; i < a.size(); ++i) {
				if (!deep_equal(a[i], b[i], depth + 1)) {
					return false;
				}
			}
			return true;
		}
		case Variant::DICTIONARY: {
			if (depth > 64) {
				return false;
			}
			const Dictionary a = left;
			const Dictionary b = right;
			if (a.size() != b.size()) {
				return false;
			}
			const Array keys = a.keys();
			for (int64_t i = 0; i < keys.size(); ++i) {
				const Variant key = keys[i];
				if (!b.has(key)) {
					return false;
				}
				if (!deep_equal(a[key], b[key], depth + 1)) {
					return false;
				}
			}
			return true;
		}
		default:
			return left == right;
	}
}

String operator_symbol(TokenType op) {
	switch (op) {
		case TokenType::PLUS:
			return "+";
		case TokenType::MINUS:
			return "-";
		case TokenType::STAR:
			return "*";
		case TokenType::SLASH:
			return "/";
		case TokenType::PERCENT:
			return "%";
		case TokenType::CARET:
			return "^";
		case TokenType::EQUAL:
			return "==";
		case TokenType::NOT_EQUAL:
			return "!=";
		case TokenType::LESS:
			return "<";
		case TokenType::LESS_EQUAL:
			return "<=";
		case TokenType::GREATER:
			return ">";
		case TokenType::GREATER_EQUAL:
			return ">=";
		default:
			return "?";
	}
}

bool finite_result(double value) {
	return std::isfinite(value);
}

bool args_type_matches(const Variant &argument, const CallableValidation::Argument &info) {
	const Variant::Type expected = info.expected_type;
	if (expected == Variant::NIL) {
		return true;
	}
	if (expected == Variant::INT || expected == Variant::FLOAT) {
		return is_number(argument);
	}
	if (expected == Variant::OBJECT) {
		if (argument.get_type() == Variant::NIL) {
			return true;
		}
		if (argument.get_type() != Variant::OBJECT) {
			return false;
		}
		if (info.class_name.is_empty()) {
			return true;
		}
		Object *object = argument;
		return object != nullptr && object->is_class(info.class_name);
	}
	return argument.get_type() == expected;
}

} // namespace

bool Evaluator::Context::fail(ErrorCode code, const String &message, int line, int column) {
	add_error(*errors, code, message, line, column, source, file);
	return false;
}

EvalOutcome Evaluator::evaluate(const ProgramPtr &program) {
	EvalOutcome outcome;
	std::vector<Error> errors;
	Context context;
	context.config = &config;
	context.registry = &registry;
	context.environment = &environment;
	context.errors = &errors;
	context.source = source;
	context.file = file;

	if (!program) {
		context.fail(ErrorCode::EVALUATION, "Cannot evaluate an empty program.", 0, 0);
		outcome.ok = false;
		outcome.errors = errors;
		return outcome;
	}

	Variant value;
	for (const ExprPtr &statement : program->statements) {
		if (!statement) {
			continue;
		}
		if (!evaluate_expr(*statement, context, value)) {
			outcome.ok = false;
			outcome.errors = errors;
			return outcome;
		}
	}

	outcome.ok = errors.empty();
	outcome.value = outcome.ok ? value : Variant();
	outcome.errors = errors;
	return outcome;
}

bool Evaluator::evaluate_expr(const Expr &expr, Context &context, Variant &out) {
	switch (expr.kind) {
		case ExprKind::NUMBER:
			out = Variant(expr.number);
			return true;
		case ExprKind::STRING:
			out = Variant(expr.text);
			return true;
		case ExprKind::BOOLEAN:
			out = Variant(expr.boolean);
			return true;
		case ExprKind::SYMBOL: {
			if (context.environment->has(expr.text)) {
				out = context.environment->get(expr.text);
				return true;
			}
			if (context.config->missing_symbol_is_error) {
				return context.fail(ErrorCode::EVALUATION, String("Undefined variable '$") + expr.text + "'.", expr.line, expr.column);
			}
			out = context.config->default_missing_symbol;
			return true;
		}
		case ExprKind::DICE: {
			if (expr.dice_sides <= 0) {
				return context.fail(ErrorCode::EVALUATION, "Dice sides must be greater than zero.", expr.line, expr.column);
			}
			if (expr.dice_count < 0) {
				return context.fail(ErrorCode::EVALUATION, "Dice count must not be negative.", expr.line, expr.column);
			}
			if (expr.dice_count > 0) {
				const int64_t remaining = static_cast<int64_t>(context.config->max_dice_count) - context.dice_count;
				if (remaining < 0 || expr.dice_count > remaining) {
					return context.fail(ErrorCode::EVALUATION,
							String("Dice limit exceeded: this evaluation would roll more than %d dice.") % static_cast<int64_t>(context.config->max_dice_count),
							expr.line, expr.column);
				}
			}
			if (context.config->rng.is_null()) {
				return context.fail(ErrorCode::INVALID_ARGUMENT, "No random number generator is configured.", expr.line, expr.column);
			}
			double total = 0.0;
			for (int64_t i = 0; i < expr.dice_count; ++i) {
				total += static_cast<double>(context.config->rng->randi_range(1, static_cast<int32_t>(expr.dice_sides)));
			}
			context.dice_count += expr.dice_count;
			out = total;
			return true;
		}
		case ExprKind::ARRAY: {
			Array array;
			for (const ExprPtr &element : expr.children) {
				if (!element) {
					continue;
				}
				Variant element_value;
				if (!evaluate_expr(*element, context, element_value)) {
					return false;
				}
				array.push_back(element_value);
			}
			out = array;
			return true;
		}
		case ExprKind::UNARY: {
			if (expr.children.size() != 1 || !expr.children[0]) {
				return context.fail(ErrorCode::EVALUATION, "Malformed unary expression.", expr.line, expr.column);
			}
			Variant operand;
			if (!evaluate_expr(*expr.children[0], context, operand)) {
				return false;
			}
			switch (expr.op) {
				case TokenType::MINUS:
				case TokenType::PLUS: {
					if (!is_number(operand)) {
						return context.fail(ErrorCode::EVALUATION,
								String("Unary operator '") + operator_symbol(expr.op) + "' requires a number, got " + value_type_label(operand) + ".",
								expr.line, expr.column);
					}
					const double number = as_double(operand);
					const double result = expr.op == TokenType::MINUS ? -number : number;
					if (!finite_result(result)) {
						return context.fail(ErrorCode::EVALUATION, "Numeric result is not finite.", expr.line, expr.column);
					}
					out = result;
					return true;
				}
				case TokenType::NOT:
					out = !is_truthy(operand);
					return true;
				default:
					return context.fail(ErrorCode::EVALUATION, "Unsupported unary operator.", expr.line, expr.column);
			}
		}
		case ExprKind::BINARY:
			return evaluate_binary(expr, context, out);
		case ExprKind::ASSIGNMENT: {
			if (expr.children.size() != 1 || !expr.children[0]) {
				return context.fail(ErrorCode::EVALUATION, "Malformed assignment expression.", expr.line, expr.column);
			}
			Variant value;
			if (!evaluate_expr(*expr.children[0], context, value)) {
				return false;
			}
			context.environment->set(expr.text, value);
			out = value;
			return true;
		}
		case ExprKind::CALL:
			return evaluate_call(expr, context, out);
	}
	return context.fail(ErrorCode::EVALUATION, "Unsupported expression kind.", expr.line, expr.column);
}

bool Evaluator::evaluate_binary(const Expr &expr, Context &context, Variant &out) {
	if (expr.children.size() != 2 || !expr.children[0] || !expr.children[1]) {
		return context.fail(ErrorCode::EVALUATION, "Malformed binary expression.", expr.line, expr.column);
	}

	if (expr.op == TokenType::AND || expr.op == TokenType::OR) {
		Variant left;
		if (!evaluate_expr(*expr.children[0], context, left)) {
			return false;
		}
		const bool left_truth = is_truthy(left);
		if (expr.op == TokenType::AND) {
			if (!left_truth) {
				out = false;
				return true;
			}
		} else if (left_truth) {
			out = true;
			return true;
		}
		Variant right;
		if (!evaluate_expr(*expr.children[1], context, right)) {
			return false;
		}
		out = is_truthy(right);
		return true;
	}

	Variant left;
	Variant right;
	if (!evaluate_expr(*expr.children[0], context, left)) {
		return false;
	}
	if (!evaluate_expr(*expr.children[1], context, right)) {
		return false;
	}

	switch (expr.op) {
		case TokenType::PLUS: {
			if (is_number(left) && is_number(right)) {
				const double result = as_double(left) + as_double(right);
				if (!finite_result(result)) {
					return context.fail(ErrorCode::EVALUATION, "Numeric result is not finite.", expr.line, expr.column);
				}
				out = result;
				return true;
			}
			if (left.get_type() == Variant::STRING && right.get_type() == Variant::STRING) {
				const String a = left;
				const String b = right;
				out = a + b;
				return true;
			}
			if (left.get_type() == Variant::ARRAY && right.get_type() == Variant::ARRAY) {
				const Array a = left;
				const Array b = right;
				Array result;
				for (int64_t i = 0; i < a.size(); ++i) {
					result.push_back(a[i]);
				}
				for (int64_t i = 0; i < b.size(); ++i) {
					result.push_back(b[i]);
				}
				out = result;
				return true;
			}
			return context.fail(ErrorCode::EVALUATION,
					String("Operator '+' cannot be applied to ") + value_type_label(left) + " and " + value_type_label(right) + ".",
					expr.line, expr.column);
		}
		case TokenType::MINUS:
		case TokenType::STAR:
		case TokenType::SLASH:
		case TokenType::PERCENT:
		case TokenType::CARET: {
			if (!is_number(left) || !is_number(right)) {
				return context.fail(ErrorCode::EVALUATION,
						String("Operator '") + operator_symbol(expr.op) + "' cannot be applied to " + value_type_label(left) + " and " + value_type_label(right) + ".",
						expr.line, expr.column);
			}
			const double a = as_double(left);
			const double b = as_double(right);
			if ((expr.op == TokenType::SLASH || expr.op == TokenType::PERCENT) && b == 0.0) {
				return context.fail(ErrorCode::DIVISION_BY_ZERO,
						expr.op == TokenType::SLASH ? "Division by zero." : "Modulo by zero.",
						expr.line, expr.column);
			}
			double result = 0.0;
			switch (expr.op) {
				case TokenType::MINUS:
					result = a - b;
					break;
				case TokenType::STAR:
					result = a * b;
					break;
				case TokenType::SLASH:
					result = a / b;
					break;
				case TokenType::PERCENT:
					result = std::fmod(a, b);
					break;
				case TokenType::CARET:
					result = std::pow(a, b);
					break;
				default:
					break;
			}
			if (!finite_result(result)) {
				return context.fail(ErrorCode::EVALUATION, "Numeric result is not finite.", expr.line, expr.column);
			}
			out = result;
			return true;
		}
		case TokenType::EQUAL:
		case TokenType::NOT_EQUAL: {
			const bool equal = deep_equal(left, right);
			out = expr.op == TokenType::EQUAL ? equal : !equal;
			return true;
		}
		case TokenType::LESS:
		case TokenType::LESS_EQUAL:
		case TokenType::GREATER:
		case TokenType::GREATER_EQUAL: {
			bool result = false;
			if (is_number(left) && is_number(right)) {
				const double a = as_double(left);
				const double b = as_double(right);
				switch (expr.op) {
					case TokenType::LESS:
						result = a < b;
						break;
					case TokenType::LESS_EQUAL:
						result = a <= b;
						break;
					case TokenType::GREATER:
						result = a > b;
						break;
					case TokenType::GREATER_EQUAL:
						result = a >= b;
						break;
					default:
						break;
				}
			} else if (left.get_type() == Variant::STRING && right.get_type() == Variant::STRING) {
				const String a = left;
				const String b = right;
				switch (expr.op) {
					case TokenType::LESS:
						result = a < b;
						break;
					case TokenType::LESS_EQUAL:
						result = a <= b;
						break;
					case TokenType::GREATER:
						result = a > b;
						break;
					case TokenType::GREATER_EQUAL:
						result = a >= b;
						break;
					default:
						break;
				}
			} else {
				return context.fail(ErrorCode::EVALUATION,
						String("Operator '") + operator_symbol(expr.op) + "' cannot compare " + value_type_label(left) + " and " + value_type_label(right) + ".",
						expr.line, expr.column);
			}
			out = result;
			return true;
		}
		default:
			return context.fail(ErrorCode::EVALUATION, "Unsupported binary operator.", expr.line, expr.column);
	}
}

bool Evaluator::validate_arguments(const std::shared_ptr<CallableValidation> &validation, const String &name, const Array &arguments, String &out_message) const {
	if (!validation || !validation->applicable) {
		return true;
	}
	const int64_t supplied = arguments.size();
	if (supplied < validation->minimum_args) {
		out_message = "Function '" + name + "' requires at least " + String::num_int64(validation->minimum_args) + " argument(s); got " + String::num_int64(supplied) + ".";
		return false;
	}
	if (!validation->vararg && supplied > validation->total_args) {
		out_message = "Function '" + name + "' takes at most " + String::num_int64(validation->total_args) + " argument(s); got " + String::num_int64(supplied) + ".";
		return false;
	}

	const int64_t check_count = std::min<int64_t>(supplied, validation->total_args);
	const int64_t described_count = std::min<int64_t>(check_count, static_cast<int64_t>(validation->arguments.size()));
	for (int64_t argument_index = 0; argument_index < described_count; ++argument_index) {
		const CallableValidation::Argument &arg_info = validation->arguments[static_cast<size_t>(argument_index)];
		if (!args_type_matches(arguments[argument_index], arg_info)) {
			const String expected_name = arg_info.expected_type == Variant::OBJECT && !arg_info.class_name.is_empty()
					? arg_info.class_name
					: Variant::get_type_name(arg_info.expected_type).to_lower();
			out_message = "Argument " + String::num_int64(argument_index + 1) + " of function '" + name + "' expects " + expected_name +
					", got " + value_type_label(arguments[argument_index]) + ".";
			return false;
		}
	}
	return true;
}

bool Evaluator::evaluate_call(const Expr &expr, Context &context, Variant &out) {
	Array arguments;
	for (const ExprPtr &argument : expr.children) {
		if (!argument) {
			continue;
		}
		Variant value;
		if (!evaluate_expr(*argument, context, value)) {
			return false;
		}
		arguments.push_back(value);
	}

	const ResolvedFunction resolved = context.registry->resolve_function(expr.text, context.config->function_mode);
	Callable function = resolved.callable;
	if (function.is_valid()) {
		String validation_error;
		if (!validate_arguments(resolved.validation, expr.text, arguments, validation_error)) {
			return context.fail(ErrorCode::INVALID_ARGUMENT, validation_error, expr.line, expr.column);
		}
		out = function.callv(arguments);
		return true;
	}

	if (context.config->enable_external_fallback && context.config->external_call_handler.is_valid()) {
		out = context.config->external_call_handler.call(expr.text, arguments);
		return true;
	}

	return context.fail(ErrorCode::FUNCTION_NOT_FOUND, String("Undefined function '") + expr.text + "'.", expr.line, expr.column);
}

} // namespace gas
