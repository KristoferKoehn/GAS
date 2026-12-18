#pragma once

#include "core/ast.h"
#include "core/runtime.h"
#include "core/types.h"

namespace gas {

struct EvalOutcome {
	bool ok = true;
	Variant value;
	std::vector<Error> errors;
};

class Evaluator {
public:
	Evaluator(const Config &p_config, const FunctionRegistry &p_registry, Environment &p_environment, const String &p_source, const String &p_file) :
			config(p_config), registry(p_registry), environment(p_environment), source(p_source), file(p_file) {}

	EvalOutcome evaluate(const ProgramPtr &program);

private:
	struct Context {
		const Config *config = nullptr;
		const FunctionRegistry *registry = nullptr;
		Environment *environment = nullptr;
		std::vector<Error> *errors = nullptr;
		String source;
		String file;
		int64_t dice_count = 0;

		bool fail(ErrorCode code, const String &message, int line, int column);
	};

	const Config &config;
	const FunctionRegistry &registry;
	Environment &environment;
	const String &source;
	const String &file;

	bool evaluate_expr(const Expr &expr, Context &context, Variant &out);
	bool evaluate_binary(const Expr &expr, Context &context, Variant &out);
	bool evaluate_call(const Expr &expr, Context &context, Variant &out);
	bool validate_arguments(const std::shared_ptr<CallableValidation> &validation, const String &name, const Array &arguments, String &out_message) const;
};

} // namespace gas
