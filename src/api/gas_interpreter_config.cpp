#include "api/gas_interpreter_config.h"

#include <godot_cpp/core/error_macros.hpp>

namespace godot {

GASInterpreterConfig::GASInterpreterConfig() {
	rng.instantiate();
}

bool GASInterpreterConfig::reject_if_frozen() {
	if (frozen) {
		ERR_PRINT("GASInterpreterConfig is frozen after being passed to a GASInterpreter.");
		return true;
	}
	return false;
}

void GASInterpreterConfig::freeze() {
	frozen = true;
}

void GASInterpreterConfig::set_function_mode(int p_mode) {
	if (reject_if_frozen()) {
		return;
	}
	ERR_FAIL_COND_MSG(p_mode < 0 || p_mode > static_cast<int>(FunctionMode::REGISTRY_AND_LIBRARY), "GASInterpreterConfig.function_mode is out of range.");
	function_mode = p_mode;
}

void GASInterpreterConfig::set_auto_load_libraries(bool p_value) {
	if (reject_if_frozen()) {
		return;
	}
	auto_load_libraries = p_value;
}

Array GASInterpreterConfig::get_library_paths() const {
	Array paths;
	for (const String &path : library_paths) {
		paths.push_back(path);
	}
	return paths;
}

void GASInterpreterConfig::set_library_paths(const Array &p_paths) {
	if (reject_if_frozen()) {
		return;
	}
	std::vector<String> converted;
	converted.reserve(static_cast<size_t>(p_paths.size()));
	for (int64_t i = 0; i < p_paths.size(); ++i) {
		const Variant entry = p_paths[i];
		ERR_FAIL_COND_MSG(entry.get_type() != Variant::STRING && entry.get_type() != Variant::STRING_NAME, "GASInterpreterConfig.library_paths must contain only strings.");
		converted.push_back(String(entry));
	}
	library_paths = std::move(converted);
}

void GASInterpreterConfig::set_library_search_recursive(bool p_value) {
	if (reject_if_frozen()) {
		return;
	}
	library_search_recursive = p_value;
}

void GASInterpreterConfig::set_library_conflict(int p_conflict) {
	if (reject_if_frozen()) {
		return;
	}
	ERR_FAIL_COND_MSG(p_conflict < 0 || p_conflict > static_cast<int>(LibraryConflict::REPORT_CONFLICT), "GASInterpreterConfig.library_conflict is out of range.");
	library_conflict = p_conflict;
}

void GASInterpreterConfig::set_enable_external_fallback(bool p_value) {
	if (reject_if_frozen()) {
		return;
	}
	enable_external_fallback = p_value;
}

void GASInterpreterConfig::set_external_call_handler(const Callable &p_handler) {
	if (reject_if_frozen()) {
		return;
	}
	external_call_handler = p_handler;
}

void GASInterpreterConfig::set_default_missing_symbol(const Variant &p_value) {
	if (reject_if_frozen()) {
		return;
	}
	default_missing_symbol = p_value;
}

void GASInterpreterConfig::set_missing_symbol_is_error(bool p_value) {
	if (reject_if_frozen()) {
		return;
	}
	missing_symbol_is_error = p_value;
}

void GASInterpreterConfig::set_ast_cache_limit(int p_limit) {
	if (reject_if_frozen()) {
		return;
	}
	ast_cache_limit = p_limit < 0 ? 0 : p_limit;
}

void GASInterpreterConfig::set_file_cache_limit(int p_limit) {
	if (reject_if_frozen()) {
		return;
	}
	file_cache_limit = p_limit < 0 ? 0 : p_limit;
}

void GASInterpreterConfig::set_rng(const Ref<RandomNumberGenerator> &p_rng) {
	if (reject_if_frozen()) {
		return;
	}
	ERR_FAIL_COND_MSG(p_rng.is_null(), "GASInterpreterConfig.rng cannot be null.");
	rng = p_rng;
}

void GASInterpreterConfig::set_profiler(const Ref<GASProfiler> &p_profiler) {
	if (reject_if_frozen()) {
		return;
	}
	profiler = p_profiler;
}

void GASInterpreterConfig::set_max_expression_depth(int p_depth) {
	if (reject_if_frozen()) {
		return;
	}
	ERR_FAIL_COND_MSG(p_depth < 1 || p_depth > 4096, "GASInterpreterConfig.max_expression_depth must be between 1 and 4096.");
	max_expression_depth = p_depth;
}

void GASInterpreterConfig::set_max_dice_count(int p_count) {
	if (reject_if_frozen()) {
		return;
	}
	ERR_FAIL_COND_MSG(p_count < 0, "GASInterpreterConfig.max_dice_count cannot be negative.");
	max_dice_count = p_count;
}

void GASInterpreterConfig::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_function_mode", "mode"), &GASInterpreterConfig::set_function_mode);
	ClassDB::bind_method(D_METHOD("get_function_mode"), &GASInterpreterConfig::get_function_mode);
	ClassDB::bind_method(D_METHOD("set_auto_load_libraries", "value"), &GASInterpreterConfig::set_auto_load_libraries);
	ClassDB::bind_method(D_METHOD("get_auto_load_libraries"), &GASInterpreterConfig::get_auto_load_libraries);
	ClassDB::bind_method(D_METHOD("set_library_paths", "paths"), &GASInterpreterConfig::set_library_paths);
	ClassDB::bind_method(D_METHOD("get_library_paths"), &GASInterpreterConfig::get_library_paths);
	ClassDB::bind_method(D_METHOD("set_library_search_recursive", "value"), &GASInterpreterConfig::set_library_search_recursive);
	ClassDB::bind_method(D_METHOD("get_library_search_recursive"), &GASInterpreterConfig::get_library_search_recursive);
	ClassDB::bind_method(D_METHOD("set_library_conflict", "conflict"), &GASInterpreterConfig::set_library_conflict);
	ClassDB::bind_method(D_METHOD("get_library_conflict"), &GASInterpreterConfig::get_library_conflict);
	ClassDB::bind_method(D_METHOD("set_enable_external_fallback", "value"), &GASInterpreterConfig::set_enable_external_fallback);
	ClassDB::bind_method(D_METHOD("get_enable_external_fallback"), &GASInterpreterConfig::get_enable_external_fallback);
	ClassDB::bind_method(D_METHOD("set_external_call_handler", "handler"), &GASInterpreterConfig::set_external_call_handler);
	ClassDB::bind_method(D_METHOD("get_external_call_handler"), &GASInterpreterConfig::get_external_call_handler);
	ClassDB::bind_method(D_METHOD("set_default_missing_symbol", "value"), &GASInterpreterConfig::set_default_missing_symbol);
	ClassDB::bind_method(D_METHOD("get_default_missing_symbol"), &GASInterpreterConfig::get_default_missing_symbol);
	ClassDB::bind_method(D_METHOD("set_missing_symbol_is_error", "value"), &GASInterpreterConfig::set_missing_symbol_is_error);
	ClassDB::bind_method(D_METHOD("get_missing_symbol_is_error"), &GASInterpreterConfig::get_missing_symbol_is_error);
	ClassDB::bind_method(D_METHOD("set_ast_cache_limit", "limit"), &GASInterpreterConfig::set_ast_cache_limit);
	ClassDB::bind_method(D_METHOD("get_ast_cache_limit"), &GASInterpreterConfig::get_ast_cache_limit);
	ClassDB::bind_method(D_METHOD("set_file_cache_limit", "limit"), &GASInterpreterConfig::set_file_cache_limit);
	ClassDB::bind_method(D_METHOD("get_file_cache_limit"), &GASInterpreterConfig::get_file_cache_limit);
	ClassDB::bind_method(D_METHOD("set_rng", "rng"), &GASInterpreterConfig::set_rng);
	ClassDB::bind_method(D_METHOD("get_rng"), &GASInterpreterConfig::get_rng);
	ClassDB::bind_method(D_METHOD("set_profiler", "profiler"), &GASInterpreterConfig::set_profiler);
	ClassDB::bind_method(D_METHOD("get_profiler"), &GASInterpreterConfig::get_profiler);
	ClassDB::bind_method(D_METHOD("set_max_expression_depth", "depth"), &GASInterpreterConfig::set_max_expression_depth);
	ClassDB::bind_method(D_METHOD("get_max_expression_depth"), &GASInterpreterConfig::get_max_expression_depth);
	ClassDB::bind_method(D_METHOD("set_max_dice_count", "count"), &GASInterpreterConfig::set_max_dice_count);
	ClassDB::bind_method(D_METHOD("get_max_dice_count"), &GASInterpreterConfig::get_max_dice_count);
	ClassDB::bind_method(D_METHOD("is_frozen"), &GASInterpreterConfig::is_frozen);
	ClassDB::bind_method(D_METHOD("freeze"), &GASInterpreterConfig::freeze);

	ADD_PROPERTY(PropertyInfo(Variant::INT, "function_mode", PROPERTY_HINT_ENUM, "NONE,REGISTRY_ONLY,LIBRARY_ONLY,REGISTRY_AND_LIBRARY"), "set_function_mode", "get_function_mode");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "auto_load_libraries"), "set_auto_load_libraries", "get_auto_load_libraries");
	ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "library_paths"), "set_library_paths", "get_library_paths");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "library_search_recursive"), "set_library_search_recursive", "get_library_search_recursive");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "library_conflict", PROPERTY_HINT_ENUM, "REGISTRY_WINS,LIBRARY_WINS,REPORT_CONFLICT"), "set_library_conflict", "get_library_conflict");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "enable_external_fallback"), "set_enable_external_fallback", "get_enable_external_fallback");
	ADD_PROPERTY(PropertyInfo(Variant::CALLABLE, "external_call_handler"), "set_external_call_handler", "get_external_call_handler");
	ADD_PROPERTY(PropertyInfo(Variant::NIL, "default_missing_symbol", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT | PROPERTY_USAGE_NIL_IS_VARIANT), "set_default_missing_symbol", "get_default_missing_symbol");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "missing_symbol_is_error"), "set_missing_symbol_is_error", "get_missing_symbol_is_error");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "ast_cache_limit"), "set_ast_cache_limit", "get_ast_cache_limit");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "file_cache_limit"), "set_file_cache_limit", "get_file_cache_limit");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "rng", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT, "RandomNumberGenerator"), "set_rng", "get_rng");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "profiler", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT, "GASProfiler"), "set_profiler", "get_profiler");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "max_expression_depth"), "set_max_expression_depth", "get_max_expression_depth");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "max_dice_count"), "set_max_dice_count", "get_max_dice_count");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "frozen"), "", "is_frozen");

	BIND_ENUM_CONSTANT(NONE);
	BIND_ENUM_CONSTANT(REGISTRY_ONLY);
	BIND_ENUM_CONSTANT(LIBRARY_ONLY);
	BIND_ENUM_CONSTANT(REGISTRY_AND_LIBRARY);
	BIND_ENUM_CONSTANT(REGISTRY_WINS);
	BIND_ENUM_CONSTANT(LIBRARY_WINS);
	BIND_ENUM_CONSTANT(REPORT_CONFLICT);
}

} // namespace godot
