#pragma once

#include "core/types.h"

#include <cstdint>
#include <string>
#include <vector>

namespace gas {

enum class TokenType : uint8_t {
	NUMBER,
	STRING,
	TRUE,
	FALSE,
	SYMBOL,
	IDENTIFIER,
	DICE,
	PLUS,
	MINUS,
	STAR,
	SLASH,
	PERCENT,
	CARET,
	EQUAL,
	NOT_EQUAL,
	LESS,
	LESS_EQUAL,
	GREATER,
	GREATER_EQUAL,
	ASSIGN,
	AND,
	OR,
	NOT,
	LPAREN,
	RPAREN,
	LBRACKET,
	RBRACKET,
	COMMA,
	SEMICOLON,
	NEWLINE,
	END,
};

struct Token {
	TokenType type = TokenType::END;
	double number = 0.0;
	bool boolean = false;
	String text; // string literal value, symbol name, or identifier name
	String lexeme; // original spelling, for diagnostics
	int64_t dice_count = 0;
	int64_t dice_sides = 0;
	int line = 1;
	int column = 1;
};

struct LexResult {
	std::vector<Token> tokens;
	std::vector<Error> errors;
};

LexResult lex_source(const String &source, const String &file = String());

const char *token_type_name(TokenType type);

} // namespace gas
