#pragma once

#include "core/ast.h"
#include "core/lexer.h"
#include "core/types.h"

namespace gas {

struct ParseOutput {
	ProgramPtr program;
	std::vector<Error> errors;
};

// Lex and parse one GAS source string. On any lexical or syntax error,
// `program` is null and `errors` contains the diagnostics.
ParseOutput parse_source(const String &source, int max_depth = 256, const String &file = String());

} // namespace gas
