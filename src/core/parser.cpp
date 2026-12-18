#include "core/parser.h"

namespace gas {

namespace {

enum Precedence : int {
	PREC_NONE = 0,
	PREC_ASSIGNMENT = 1,
	PREC_OR = 2,
	PREC_AND = 3,
	PREC_EQUALITY = 4,
	PREC_COMPARISON = 5,
	PREC_TERM = 6,
	PREC_FACTOR = 7,
	PREC_POWER = 8,
};

int binary_precedence(TokenType type) {
	switch (type) {
		case TokenType::ASSIGN:
			return PREC_ASSIGNMENT;
		case TokenType::OR:
			return PREC_OR;
		case TokenType::AND:
			return PREC_AND;
		case TokenType::EQUAL:
		case TokenType::NOT_EQUAL:
			return PREC_EQUALITY;
		case TokenType::LESS:
		case TokenType::LESS_EQUAL:
		case TokenType::GREATER:
		case TokenType::GREATER_EQUAL:
			return PREC_COMPARISON;
		case TokenType::PLUS:
		case TokenType::MINUS:
			return PREC_TERM;
		case TokenType::STAR:
		case TokenType::SLASH:
		case TokenType::PERCENT:
			return PREC_FACTOR;
		case TokenType::CARET:
			return PREC_POWER;
		default:
			return PREC_NONE;
	}
}

bool is_right_associative(TokenType type) {
	return type == TokenType::ASSIGN || type == TokenType::CARET;
}

struct CounterGuard {
	int &counter;
	explicit CounterGuard(int &p_counter) :
			counter(p_counter) { counter += 1; }
	~CounterGuard() { counter -= 1; }
};

class PrattParser {
public:
	PrattParser(const std::vector<Token> &p_tokens, int p_max_depth, const String &p_source, const String &p_file) :
			tokens(p_tokens), max_depth(p_max_depth < 1 ? 1 : p_max_depth), source(p_source), file(p_file) {}

	ProgramPtr parse() {
		ProgramPtr program = std::make_shared<Program>();

		while (true) {
			skip_separators();
			if (at_end_raw()) {
				break;
			}

			const size_t before = current;
			ExprPtr statement = parse_expression(PREC_ASSIGNMENT);
			if (statement) {
				program->statements.push_back(statement);
			}

			if (at_end_raw()) {
				break;
			}
			if (is_separator_raw(peek_raw().type)) {
				continue;
			}
			if (statement) {
				error_at(peek_raw(), "Expected a newline or ';' between statements.");
			}
			synchronize();
			if (current == before) {
				current += 1; // Defensive: guarantee forward progress.
			}
		}

		if (!errors.empty()) {
			return ProgramPtr();
		}
		return program;
	}

	const std::vector<Error> &get_errors() const { return errors; }

private:
	const std::vector<Token> &tokens;
	int max_depth;
	const String &source;
	String file;
	int current = 0;
	int nested_depth = 0;
	int recursion_depth = 0;
	std::vector<Error> errors;

	const Token &peek_raw() const { return tokens[current < static_cast<int>(tokens.size()) ? current : static_cast<int>(tokens.size()) - 1]; }

	bool at_end_raw() const { return peek_raw().type == TokenType::END; }

	bool is_separator_raw(TokenType type) const {
		return type == TokenType::NEWLINE || type == TokenType::SEMICOLON;
	}

	void skip_separators() {
		while (current < static_cast<int>(tokens.size()) && is_separator_raw(tokens[current].type)) {
			current += 1;
		}
	}

	void skip_newlines() {
		while (current < static_cast<int>(tokens.size()) && tokens[current].type == TokenType::NEWLINE) {
			current += 1;
		}
	}

	// Inside (), [] and call argument lists newlines are insignificant.
	void skip_nested_newlines() {
		if (nested_depth > 0) {
			skip_newlines();
		}
	}

	const Token &peek() {
		skip_nested_newlines();
		return peek_raw();
	}

	Token advance() {
		skip_nested_newlines();
		const Token token = peek_raw();
		if (!at_end_raw()) {
			current += 1;
		}
		return token;
	}

	bool check(TokenType type) { return peek().type == type; }

	bool match(TokenType type) {
		if (!check(type)) {
			return false;
		}
		advance();
		return true;
	}

	void error_at(const Token &token, const String &message) {
		add_error(errors, ErrorCode::PARSE, message, token.line, token.column, source, file);
	}

	void error_at_peek(const String &message) {
		error_at(peek(), message);
	}

	void synchronize() {
		while (current < static_cast<int>(tokens.size()) && !at_end_raw() && !is_separator_raw(peek_raw().type)) {
			current += 1;
		}
	}

	ExprPtr accept(ExprPtr node) {
		if (!node) {
			return ExprPtr();
		}
		if (node->depth > max_depth) {
			add_error(errors, ErrorCode::PARSE,
					String("Expression is too deeply nested (configured limit is %d).") % static_cast<int64_t>(max_depth),
					node->line, node->column, source, file);
			return ExprPtr();
		}
		return node;
	}

	ExprPtr parse_expression(int min_precedence) {
		if (recursion_depth >= max_depth) {
			error_at_peek(String("Expression is too deeply nested (configured limit is %d).") % static_cast<int64_t>(max_depth));
			return ExprPtr();
		}
		CounterGuard recursion_guard(recursion_depth);

		ExprPtr left = parse_prefix();
		if (!left) {
			return ExprPtr();
		}

		while (true) {
			const Token next = peek();
			const int precedence = binary_precedence(next.type);
			if (precedence == PREC_NONE || precedence < min_precedence) {
				break;
			}

			Token op = advance();
			if (op.type == TokenType::ASSIGN) {
				if (left->kind != ExprKind::SYMBOL) {
					error_at(op, "Invalid assignment target. Only variables can be assigned.");
					return ExprPtr();
				}
				skip_newlines();
				ExprPtr value = parse_expression(PREC_ASSIGNMENT);
				if (!value) {
					return ExprPtr();
				}
				left = accept(make_assignment_expr(left->text, value, left->line, left->column));
				if (!left) {
					return ExprPtr();
				}
				continue;
			}

			skip_newlines();
			const int rhs_precedence = precedence + (is_right_associative(op.type) ? 0 : 1);
			ExprPtr right = parse_expression(rhs_precedence);
			if (!right) {
				return ExprPtr();
			}
			left = accept(make_binary_expr(op.type, left, right, op.line, op.column));
			if (!left) {
				return ExprPtr();
			}
		}

		return left;
	}

	ExprPtr parse_prefix() {
		const Token token = advance();

		switch (token.type) {
			case TokenType::NUMBER:
				return make_number_expr(token.number, token.line, token.column);
			case TokenType::STRING:
				return make_string_expr(token.text, token.line, token.column);
			case TokenType::TRUE:
			case TokenType::FALSE:
				return make_boolean_expr(token.boolean, token.line, token.column);
			case TokenType::SYMBOL:
				return accept(make_symbol_expr(token.text, token.line, token.column));
			case TokenType::DICE:
				return make_dice_expr(token.dice_count, token.dice_sides, token.line, token.column);
			case TokenType::IDENTIFIER:
				if (check(TokenType::LPAREN)) {
					ExprPtr call = parse_function_call(token);
					return call ? accept(call) : ExprPtr();
				}
				return accept(make_symbol_expr(token.text, token.line, token.column));
			case TokenType::LPAREN: {
				ExprPtr inner;
				bool closed = false;
				{
					CounterGuard nested_guard(nested_depth);
					inner = parse_expression(PREC_ASSIGNMENT);
					if (inner) {
						if (check(TokenType::RPAREN)) {
							advance();
							closed = true;
						} else {
							error_at_peek("Expected ')' after expression.");
						}
					}
				}
				return closed ? inner : ExprPtr();
			}
			case TokenType::LBRACKET:
				return parse_array_literal(token);
			case TokenType::MINUS:
			case TokenType::PLUS: {
				skip_newlines();
				ExprPtr child = parse_expression(PREC_POWER);
				if (!child) {
					return ExprPtr();
				}
				return accept(make_unary_expr(token.type, child, token.line, token.column));
			}
			case TokenType::NOT: {
				skip_newlines();
				ExprPtr child = parse_expression(PREC_EQUALITY);
				if (!child) {
					return ExprPtr();
				}
				return accept(make_unary_expr(token.type, child, token.line, token.column));
			}
			case TokenType::END:
				error_at(token, "Unexpected end of input; expected an expression.");
				return ExprPtr();
			default: {
				String shown = token.lexeme.is_empty() ? String(token_type_name(token.type)) : token.lexeme;
				error_at(token, String("Expected an expression, found '") + shown + "'.");
				return ExprPtr();
			}
		}
	}

	ExprPtr parse_function_call(const Token &name_token) {
		advance(); // '('
		std::vector<ExprPtr> arguments;
		{
			CounterGuard nested_guard(nested_depth);
			if (!check(TokenType::RPAREN)) {
				while (true) {
					ExprPtr argument = parse_expression(PREC_ASSIGNMENT);
					if (!argument) {
						return ExprPtr();
					}
					arguments.push_back(argument);
					if (check(TokenType::COMMA)) {
						advance();
						if (check(TokenType::RPAREN)) {
							break; // Allow trailing comma.
						}
						continue;
					}
					break;
				}
			}
			if (!check(TokenType::RPAREN)) {
				error_at_peek(String("Expected ')' after arguments to '") + name_token.text + "'.");
				return ExprPtr();
			}
			advance();
		}
		return make_call_expr(name_token.text, arguments, name_token.line, name_token.column);
	}

	ExprPtr parse_array_literal(const Token &open_token) {
		std::vector<ExprPtr> elements;
		{
			CounterGuard nested_guard(nested_depth);
			if (!check(TokenType::RBRACKET)) {
				while (true) {
					ExprPtr element = parse_expression(PREC_ASSIGNMENT);
					if (!element) {
						return ExprPtr();
					}
					elements.push_back(element);
					if (check(TokenType::COMMA)) {
						advance();
						if (check(TokenType::RBRACKET)) {
							break; // Allow trailing comma.
						}
						continue;
					}
					break;
				}
			}
			if (!check(TokenType::RBRACKET)) {
				error_at_peek("Expected ']' after array elements.");
				return ExprPtr();
			}
			advance();
		}
		return make_array_expr(elements, open_token.line, open_token.column);
	}
};

} // namespace

ParseOutput parse_source(const String &source, int max_depth, const String &file) {
	ParseOutput output;
	LexResult lexed = lex_source(source, file);
	if (!lexed.errors.empty()) {
		output.errors = std::move(lexed.errors);
		return output;
	}

	PrattParser parser(lexed.tokens, max_depth, source, file);
	ProgramPtr program = parser.parse();
	output.errors = parser.get_errors();
	if (!output.errors.empty()) {
		return output;
	}
	output.program = program;
	return output;
}

} // namespace gas
