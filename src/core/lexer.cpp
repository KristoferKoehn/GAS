#include "core/lexer.h"

#include <godot_cpp/variant/string.hpp>

#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <limits>

namespace gas {

namespace {

bool is_ascii_digit(char32_t c) {
	return c >= U'0' && c <= U'9';
}

bool is_ident_start(char32_t c) {
	return (c >= U'a' && c <= U'z') || (c >= U'A' && c <= U'Z') || c == U'_';
}

bool is_ident_continue(char32_t c) {
	return is_ident_start(c) || is_ascii_digit(c);
}

bool is_hex_digit(char32_t c) {
	return is_ascii_digit(c) || (c >= U'a' && c <= U'f') || (c >= U'A' && c <= U'F');
}

String codepoint_string(char32_t c) {
	return String::chr(static_cast<int64_t>(c));
}

String u32_to_string(const std::u32string &value) {
	String result;
	for (char32_t c : value) {
		result += codepoint_string(c);
	}
	return result;
}

std::u32string to_u32(const String &source) {
	std::u32string result;
	const int64_t length = source.length();
	result.reserve(static_cast<size_t>(length));
	for (int64_t i = 0; i < length; ++i) {
		result.push_back(static_cast<char32_t>(source.unicode_at(i)));
	}
	return result;
}

class Lexer {
public:
	Lexer(const String &p_source, const String &p_file) :
			source_text(p_source), file(p_file), chars(to_u32(p_source)) {}

	LexResult run() {
		while (pos < chars.size()) {
			const char32_t c = chars[pos];

			if (c == U' ' || c == U'\t' || c == U'\r' || c == U'\f' || c == U'\v') {
				advance();
				continue;
			}
			if (c == U'\n') {
				const int line = current_line;
				const int column = current_column;
				advance();
				Token token;
				token.type = TokenType::NEWLINE;
				token.lexeme = "\n";
				token.line = line;
				token.column = column;
				tokens.push_back(token);
				continue;
			}
			if (c == U'#' || (c == U'/' && peek_char(1) == U'/')) {
				while (pos < chars.size() && chars[pos] != U'\n') {
					advance();
				}
				continue;
			}
			if (is_ident_start(c)) {
				scan_identifier();
				continue;
			}
			if (is_ascii_digit(c) || (c == U'.' && is_ascii_digit(peek_char(1)))) {
				scan_number();
				continue;
			}
			if (c == U'"') {
				scan_string();
				continue;
			}
			if (c == U'$') {
				scan_symbol();
				continue;
			}

			scan_operator();
		}

		Token eof;
		eof.type = TokenType::END;
		eof.lexeme = "end of input";
		eof.line = current_line;
		eof.column = current_column;
		tokens.push_back(eof);

		LexResult result;
		result.tokens = std::move(tokens);
		result.errors = std::move(errors);
		return result;
	}

private:
	const String &source_text;
	String file;
	std::u32string chars;
	size_t pos = 0;
	int current_line = 1;
	int current_column = 1;
	std::vector<Token> tokens;
	std::vector<Error> errors;

	char32_t peek_char(size_t offset) const {
		if (pos + offset >= chars.size()) {
			return U'\0';
		}
		return chars[pos + offset];
	}

	char32_t advance() {
		const char32_t c = chars[pos++];
		if (c == U'\n') {
			current_line += 1;
			current_column = 1;
		} else {
			current_column += 1;
		}
		return c;
	}

	void lex_error(const String &message, int line, int column) {
		add_error(errors, ErrorCode::LEXICAL, message, line, column, source_text, file);
	}

	Token make_token(TokenType type, size_t start, int line, int column) const {
		Token token;
		token.type = type;
		token.lexeme = u32_to_string(chars.substr(start, pos - start));
		token.line = line;
		token.column = column;
		return token;
	}

	void push_simple(TokenType type, size_t start, int line, int column) {
		tokens.push_back(make_token(type, start, line, column));
	}

	bool scan_unsigned(size_t start, size_t end, int64_t &out) const {
		int64_t value = 0;
		for (size_t i = start; i < end; ++i) {
			const int digit = static_cast<int>(chars[i] - U'0');
			if (value > (std::numeric_limits<int64_t>::max() - digit) / 10) {
				return false;
			}
			value = value * 10 + digit;
		}
		out = value;
		return true;
	}

	void scan_identifier() {
		const size_t start = pos;
		const int line = current_line;
		const int column = current_column;
		while (pos < chars.size() && is_ident_continue(chars[pos])) {
			advance();
		}
		const String name = u32_to_string(chars.substr(start, pos - start));

		Token token;
		if (name == "true") {
			token.type = TokenType::TRUE;
			token.boolean = true;
		} else if (name == "false") {
			token.type = TokenType::FALSE;
			token.boolean = false;
		} else if (name == "and") {
			token.type = TokenType::AND;
		} else if (name == "or") {
			token.type = TokenType::OR;
		} else if (name == "not") {
			token.type = TokenType::NOT;
		} else {
			token.type = TokenType::IDENTIFIER;
			token.text = name;
		}
		token.lexeme = name;
		token.line = line;
		token.column = column;
		tokens.push_back(token);
	}

	void scan_symbol() {
		const size_t start = pos;
		const int line = current_line;
		const int column = current_column;
		advance(); // '$'
		if (pos >= chars.size() || !is_ident_start(chars[pos])) {
			lex_error("Expected a variable name after '$'.", line, column);
			push_simple(TokenType::SYMBOL, start, line, column);
			return;
		}
		const size_t name_start = pos;
		while (pos < chars.size() && is_ident_continue(chars[pos])) {
			advance();
		}
		Token token = make_token(TokenType::SYMBOL, start, line, column);
		token.text = u32_to_string(chars.substr(name_start, pos - name_start));
		tokens.push_back(token);
	}

	void scan_string() {
		const size_t start = pos;
		const int line = current_line;
		const int column = current_column;
		advance(); // opening quote
		String value;
		bool closed = false;
		while (pos < chars.size()) {
			const char32_t c = chars[pos];
			if (c == U'\n') {
				break;
			}
			if (c == U'"') {
				advance();
				closed = true;
				break;
			}
			if (c == U'\\') {
				const int escape_line = current_line;
				const int escape_column = current_column;
				advance();
				if (pos >= chars.size() || chars[pos] == U'\n') {
					break;
				}
				const char32_t escaped = advance();
				switch (escaped) {
					case U'n':
						value += "\n";
						break;
					case U'r':
						value += "\r";
						break;
					case U't':
						value += "\t";
						break;
					case U'\\':
						value += "\\";
						break;
					case U'"':
						value += "\"";
						break;
					default:
						lex_error(String("Unknown escape sequence '\\") + codepoint_string(escaped) + "' in string literal.", escape_line, escape_column);
						value += codepoint_string(escaped);
						break;
				}
				continue;
			}
			value += codepoint_string(c);
			advance();
		}

		if (!closed) {
			lex_error("Unterminated string literal.", line, column);
			return;
		}

		Token token = make_token(TokenType::STRING, start, line, column);
		token.text = value;
		tokens.push_back(token);
	}

	void scan_number() {
		const size_t start = pos;
		const int line = current_line;
		const int column = current_column;

		if (chars[pos] == U'.') {
			advance();
			while (pos < chars.size() && is_ascii_digit(chars[pos])) {
				advance();
			}
		} else {
			const size_t int_start = pos;
			while (pos < chars.size() && is_ascii_digit(chars[pos])) {
				advance();
			}
			if (pos < chars.size() && (chars[pos] == U'd' || chars[pos] == U'D')) {
				const size_t count_start = int_start;
				const size_t count_end = pos;
				advance(); // d
				const size_t sides_start = pos;
				while (pos < chars.size() && is_ascii_digit(chars[pos])) {
					advance();
				}
				if (pos == sides_start) {
					lex_error("Invalid dice literal: expected a side count after 'd'.", line, column);
					return;
				}
				if (pos < chars.size() && is_ident_continue(chars[pos])) {
					while (pos < chars.size() && is_ident_continue(chars[pos])) {
						advance();
					}
					lex_error("Invalid dice literal.", line, column);
					return;
				}
				int64_t dice_count = 0;
				int64_t dice_sides = 0;
				if (!scan_unsigned(count_start, count_end, dice_count) ||
						!scan_unsigned(sides_start, pos, dice_sides) ||
						dice_count > std::numeric_limits<int32_t>::max() ||
						dice_sides > std::numeric_limits<int32_t>::max()) {
					lex_error("Dice literal is out of range.", line, column);
					return;
				}
				Token token = make_token(TokenType::DICE, start, line, column);
				token.dice_count = dice_count;
				token.dice_sides = dice_sides;
				tokens.push_back(token);
				return;
			}
			if (pos < chars.size() && chars[pos] == U'.') {
				advance();
				while (pos < chars.size() && is_ascii_digit(chars[pos])) {
					advance();
				}
			}
		}

		if (pos < chars.size() && (chars[pos] == U'e' || chars[pos] == U'E')) {
			size_t lookahead = pos + 1;
			if (lookahead < chars.size() && (chars[lookahead] == U'+' || chars[lookahead] == U'-')) {
				lookahead += 1;
			}
			const size_t exponent_digits_start = lookahead;
			while (lookahead < chars.size() && is_ascii_digit(chars[lookahead])) {
				lookahead += 1;
			}
			if (lookahead == exponent_digits_start) {
				while (pos < chars.size() && is_ident_continue(chars[pos])) {
					advance();
				}
				lex_error("Invalid number literal.", line, column);
				return;
			}
			while (pos < lookahead) {
				advance();
			}
		}

		if (pos < chars.size() && (is_ident_continue(chars[pos]) || chars[pos] == U'.')) {
			while (pos < chars.size() && (is_ident_continue(chars[pos]) || chars[pos] == U'.')) {
				advance();
			}
			lex_error("Invalid number literal.", line, column);
			return;
		}

		const std::string spelling = string_to_utf8(u32_to_string(chars.substr(start, pos - start)));
		errno = 0;
		char *end = nullptr;
		const double parsed = std::strtod(spelling.c_str(), &end);
		if (end == spelling.c_str() || *end != '\0' || errno == ERANGE || !std::isfinite(parsed)) {
			lex_error("Number literal is out of range.", line, column);
			return;
		}

		Token token = make_token(TokenType::NUMBER, start, line, column);
		token.number = parsed;
		tokens.push_back(token);
	}

	void scan_operator() {
		const size_t start = pos;
		const int line = current_line;
		const int column = current_column;
		const char32_t c = chars[pos];
		const char32_t next = peek_char(1);

		switch (c) {
			case U'=':
				if (next == U'=') {
					advance();
					advance();
					push_simple(TokenType::EQUAL, start, line, column);
				} else {
					advance();
					push_simple(TokenType::ASSIGN, start, line, column);
				}
				return;
			case U'!':
				if (next == U'=') {
					advance();
					advance();
					push_simple(TokenType::NOT_EQUAL, start, line, column);
				} else {
					advance();
					push_simple(TokenType::NOT, start, line, column);
				}
				return;
			case U'<':
				if (next == U'=') {
					advance();
					advance();
					push_simple(TokenType::LESS_EQUAL, start, line, column);
				} else {
					advance();
					push_simple(TokenType::LESS, start, line, column);
				}
				return;
			case U'>':
				if (next == U'=') {
					advance();
					advance();
					push_simple(TokenType::GREATER_EQUAL, start, line, column);
				} else {
					advance();
					push_simple(TokenType::GREATER, start, line, column);
				}
				return;
			case U'&':
				if (next == U'&') {
					advance();
					advance();
					push_simple(TokenType::AND, start, line, column);
				} else {
					advance();
					lex_error("Unexpected character '&'. Use 'and' or '&&'.", line, column);
				}
				return;
			case U'|':
				if (next == U'|') {
					advance();
					advance();
					push_simple(TokenType::OR, start, line, column);
				} else {
					advance();
					lex_error("Unexpected character '|'. Use 'or' or '||'.", line, column);
				}
				return;
			case U'+':
				advance();
				push_simple(TokenType::PLUS, start, line, column);
				return;
			case U'-':
				advance();
				push_simple(TokenType::MINUS, start, line, column);
				return;
			case U'*':
				advance();
				push_simple(TokenType::STAR, start, line, column);
				return;
			case U'/':
				advance();
				push_simple(TokenType::SLASH, start, line, column);
				return;
			case U'%':
				advance();
				push_simple(TokenType::PERCENT, start, line, column);
				return;
			case U'^':
				advance();
				push_simple(TokenType::CARET, start, line, column);
				return;
			case U'(':
				advance();
				push_simple(TokenType::LPAREN, start, line, column);
				return;
			case U')':
				advance();
				push_simple(TokenType::RPAREN, start, line, column);
				return;
			case U'[':
				advance();
				push_simple(TokenType::LBRACKET, start, line, column);
				return;
			case U']':
				advance();
				push_simple(TokenType::RBRACKET, start, line, column);
				return;
			case U',':
				advance();
				push_simple(TokenType::COMMA, start, line, column);
				return;
			case U';':
				advance();
				push_simple(TokenType::SEMICOLON, start, line, column);
				return;
			default:
				advance();
				lex_error(String("Unexpected character '") + codepoint_string(c) + "'.", line, column);
				return;
		}
	}
};

} // namespace

LexResult lex_source(const String &source, const String &file) {
	Lexer lexer(source, file);
	return lexer.run();
}

const char *token_type_name(TokenType type) {
	switch (type) {
		case TokenType::NUMBER:
			return "number";
		case TokenType::STRING:
			return "string";
		case TokenType::TRUE:
		case TokenType::FALSE:
			return "boolean";
		case TokenType::SYMBOL:
			return "variable";
		case TokenType::IDENTIFIER:
			return "identifier";
		case TokenType::DICE:
			return "dice";
		case TokenType::PLUS:
			return "'+'";
		case TokenType::MINUS:
			return "'-'";
		case TokenType::STAR:
			return "'*'";
		case TokenType::SLASH:
			return "'/'";
		case TokenType::PERCENT:
			return "'%'";
		case TokenType::CARET:
			return "'^'";
		case TokenType::EQUAL:
			return "'=='";
		case TokenType::NOT_EQUAL:
			return "'!='";
		case TokenType::LESS:
			return "'<'";
		case TokenType::LESS_EQUAL:
			return "'<='";
		case TokenType::GREATER:
			return "'>'";
		case TokenType::GREATER_EQUAL:
			return "'>='";
		case TokenType::ASSIGN:
			return "'='";
		case TokenType::AND:
			return "'and'";
		case TokenType::OR:
			return "'or'";
		case TokenType::NOT:
			return "'not'";
		case TokenType::LPAREN:
			return "'('";
		case TokenType::RPAREN:
			return "')'";
		case TokenType::LBRACKET:
			return "'['";
		case TokenType::RBRACKET:
			return "']'";
		case TokenType::COMMA:
			return "','";
		case TokenType::SEMICOLON:
			return "';'";
		case TokenType::NEWLINE:
			return "newline";
		case TokenType::END:
			return "end of input";
	}
	return "token";
}

} // namespace gas
