#pragma once

#include <godot_cpp/classes/random_number_generator.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/variant.hpp>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace gas {

// Engine internals live in namespace `gas`; Godot value and object types are
// used unqualified throughout the core implementation.
using namespace godot;

// These numeric values mirror the public GASError::Code enum.
enum class ErrorCode : int {
	LEXICAL = 0,
	PARSE = 1,
	EVALUATION = 2,
	IO = 3,
	FUNCTION_NOT_FOUND = 4,
	DIVISION_BY_ZERO = 5,
	INVALID_ARGUMENT = 6,
};

// Numeric values mirror GASInterpreterConfig::FunctionMode.
enum FunctionModeValue : int {
	FUNCTION_MODE_NONE = 0,
	FUNCTION_MODE_REGISTRY_ONLY = 1,
	FUNCTION_MODE_LIBRARY_ONLY = 2,
	FUNCTION_MODE_REGISTRY_AND_LIBRARY = 3,
};

// Numeric values mirror GASInterpreterConfig::LibraryConflict.
enum LibraryConflictValue : int {
	CONFLICT_REGISTRY_WINS = 0,
	CONFLICT_LIBRARY_WINS = 1,
	CONFLICT_REPORT = 2,
};

struct Error {
	ErrorCode code = ErrorCode::EVALUATION;
	String message;
	int line = 0;
	int column = 0;
	// The exact GAS text that produced the error, when applicable.
	String source;
	// The file the source came from, when applicable.
	String file;
};

struct ProfilerState {
	int64_t ast_cache_hits = 0;
	int64_t ast_cache_misses = 0;
	int64_t file_cache_hits = 0;
	int64_t file_cache_misses = 0;
	int64_t parse_count = 0;
	int64_t parse_usec = 0;
	int64_t evaluate_count = 0;
	int64_t evaluate_usec = 0;
	int64_t enqueue_count = 0;
	int64_t enqueue_usec = 0;
	int64_t flush_count = 0;
	int64_t flush_usec = 0;
	int64_t error_count = 0;
	int64_t warning_count = 0;
	int64_t max_queue_depth = 0;
	int64_t symbol_count = 0;
	int64_t ast_cache_size = 0;
	int64_t file_cache_size = 0;

	void reset();
};

struct Config {
	int function_mode = FUNCTION_MODE_REGISTRY_AND_LIBRARY;
	bool auto_load_libraries = true;
	std::vector<String> library_paths;
	bool library_search_recursive = true;
	int library_conflict = CONFLICT_REGISTRY_WINS;
	bool enable_external_fallback = false;
	Callable external_call_handler;
	Variant default_missing_symbol = Variant(0);
	bool missing_symbol_is_error = false;
	int ast_cache_limit = 256;
	int file_cache_limit = 64;
	Ref<RandomNumberGenerator> rng;
	std::shared_ptr<ProfilerState> profiler;
	int max_expression_depth = 256;
	int max_dice_count = 1000;
};

struct ResultData {
	bool ok = true;
	Variant value;
	std::vector<Error> errors;
	std::vector<Error> warnings;
	Dictionary symbols;
};

inline bool is_library_mode(int mode) {
	return mode == FUNCTION_MODE_LIBRARY_ONLY || mode == FUNCTION_MODE_REGISTRY_AND_LIBRARY;
}

inline void add_error(std::vector<Error> &errors, ErrorCode code, const String &message, int line = 0, int column = 0, const String &source = String(), const String &file = String()) {
	Error error;
	error.code = code;
	error.message = message;
	error.line = line;
	error.column = column;
	error.source = source;
	error.file = file;
	errors.push_back(error);
}

std::string string_to_utf8(const String &value);
String string_from_utf8(const std::string &value);
uint64_t hash_string(const String &value);
int64_t now_usec();
Dictionary snapshot_variables(const Dictionary &variables);
bool is_number(const Variant &value);
String value_type_label(const Variant &value);

} // namespace gas
