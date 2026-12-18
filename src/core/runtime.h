#pragma once

#include "core/types.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace gas {

class Environment {
public:
	Variant get(const String &name) const;
	bool has(const String &name) const;
	void set(const String &name, const Variant &value);
	void clear();
	int64_t size() const;
	const Dictionary &variables() const { return variables_; }
	Dictionary snapshot() const;

private:
	Dictionary variables_;
};

enum class LibraryAddResult {
	ADDED,
	BLOCKED_BY_EXPLICIT,
	DUPLICATE_LIBRARY,
};

// Argument metadata captured once when a callable is registered or loaded.
// This keeps call-time validation O(arguments) instead of scanning
// Object::get_method_list() on every GAS function call.
struct CallableValidation {
	struct Argument {
		Variant::Type expected_type = Variant::NIL;
		String class_name;
	};

	bool applicable = false;
	int64_t minimum_args = 0;
	int64_t total_args = 0;
	bool vararg = false;
	std::vector<Argument> arguments;
};

struct ResolvedFunction {
	Callable callable;
	std::shared_ptr<CallableValidation> validation;
};

class FunctionRegistry {
public:
	void register_explicit(const String &name, const Callable &callable);
	void clear_explicit();
	void clear_library();
	void clear();
	bool has_explicit(const String &name) const;
	bool has_library(const String &name) const;
	Callable resolve(const String &name, int function_mode) const;
	ResolvedFunction resolve_function(const String &name, int function_mode) const;
	LibraryAddResult add_library_entry(const String &name, const Callable &callable, int conflict_mode);

private:
	struct Entry {
		Callable callable;
		std::shared_ptr<CallableValidation> validation;
	};

	std::map<std::string, Entry> explicit_functions;
	std::map<std::string, Entry> library_functions;

	static Entry make_entry(const Callable &callable);
};

} // namespace gas
