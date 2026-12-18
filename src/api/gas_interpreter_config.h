#pragma once

#include "api/gas_profiler.h"

#include <godot_cpp/classes/random_number_generator.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/variant.hpp>

#include <vector>

namespace godot {

class GASInterpreterConfig : public RefCounted {
	GDCLASS(GASInterpreterConfig, RefCounted);

public:
	enum FunctionMode {
		NONE = 0,
		REGISTRY_ONLY = 1,
		LIBRARY_ONLY = 2,
		REGISTRY_AND_LIBRARY = 3,
	};

	enum LibraryConflict {
		REGISTRY_WINS = 0,
		LIBRARY_WINS = 1,
		REPORT_CONFLICT = 2,
	};

	GASInterpreterConfig();

	int get_function_mode() const { return function_mode; }
	void set_function_mode(int p_mode);
	bool get_auto_load_libraries() const { return auto_load_libraries; }
	void set_auto_load_libraries(bool p_value);
	Array get_library_paths() const;
	void set_library_paths(const Array &p_paths);
	bool get_library_search_recursive() const { return library_search_recursive; }
	void set_library_search_recursive(bool p_value);
	int get_library_conflict() const { return library_conflict; }
	void set_library_conflict(int p_conflict);
	bool get_enable_external_fallback() const { return enable_external_fallback; }
	void set_enable_external_fallback(bool p_value);
	Callable get_external_call_handler() const { return external_call_handler; }
	void set_external_call_handler(const Callable &p_handler);
	Variant get_default_missing_symbol() const { return default_missing_symbol; }
	void set_default_missing_symbol(const Variant &p_value);
	bool get_missing_symbol_is_error() const { return missing_symbol_is_error; }
	void set_missing_symbol_is_error(bool p_value);
	int get_ast_cache_limit() const { return ast_cache_limit; }
	void set_ast_cache_limit(int p_limit);
	int get_file_cache_limit() const { return file_cache_limit; }
	void set_file_cache_limit(int p_limit);
	Ref<RandomNumberGenerator> get_rng() const { return rng; }
	void set_rng(const Ref<RandomNumberGenerator> &p_rng);
	Ref<GASProfiler> get_profiler() const { return profiler; }
	void set_profiler(const Ref<GASProfiler> &p_profiler);
	int get_max_expression_depth() const { return max_expression_depth; }
	void set_max_expression_depth(int p_depth);
	int get_max_dice_count() const { return max_dice_count; }
	void set_max_dice_count(int p_count);

	bool is_frozen() const { return frozen; }
	void freeze();

protected:
	static void _bind_methods();

private:
	int function_mode = static_cast<int>(FunctionMode::REGISTRY_AND_LIBRARY);
	bool auto_load_libraries = true;
	std::vector<String> library_paths;
	bool library_search_recursive = true;
	int library_conflict = static_cast<int>(LibraryConflict::REGISTRY_WINS);
	bool enable_external_fallback = false;
	Callable external_call_handler;
	Variant default_missing_symbol = Variant(0);
	bool missing_symbol_is_error = false;
	int ast_cache_limit = 256;
	int file_cache_limit = 64;
	Ref<RandomNumberGenerator> rng;
	Ref<GASProfiler> profiler;
	int max_expression_depth = 256;
	int max_dice_count = 1000;
	bool frozen = false;

	bool reject_if_frozen();
};

} // namespace godot

VARIANT_ENUM_CAST(godot::GASInterpreterConfig::FunctionMode);
VARIANT_ENUM_CAST(godot::GASInterpreterConfig::LibraryConflict);
