#include "api/gas_interpreter.h"

#include "api/convert.h"
#include "core/engine.h"

#include <godot_cpp/core/error_macros.hpp>
#include <godot_cpp/core/memory.hpp>
#include <godot_cpp/variant/callable.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {

namespace {

gas::Config config_to_snapshot(const Ref<GASInterpreterConfig> &config) {
	gas::Config snapshot;
	if (config.is_null()) {
		return snapshot;
	}
	snapshot.function_mode = config->get_function_mode();
	snapshot.auto_load_libraries = config->get_auto_load_libraries();
	const Array paths = config->get_library_paths();
	for (int64_t i = 0; i < paths.size(); ++i) {
		snapshot.library_paths.push_back(String(paths[i]));
	}
	snapshot.library_search_recursive = config->get_library_search_recursive();
	snapshot.library_conflict = config->get_library_conflict();
	snapshot.enable_external_fallback = config->get_enable_external_fallback();
	snapshot.external_call_handler = config->get_external_call_handler();
	snapshot.default_missing_symbol = config->get_default_missing_symbol();
	snapshot.missing_symbol_is_error = config->get_missing_symbol_is_error();
	snapshot.ast_cache_limit = config->get_ast_cache_limit();
	snapshot.file_cache_limit = config->get_file_cache_limit();
	snapshot.rng = config->get_rng();
	snapshot.max_expression_depth = config->get_max_expression_depth();
	snapshot.max_dice_count = config->get_max_dice_count();
	const Ref<GASProfiler> profiler = config->get_profiler();
	if (profiler.is_valid()) {
		snapshot.profiler = profiler->get_state();
	}
	return snapshot;
}

} // namespace

GASInterpreter::GASInterpreter() {
	initialize_with_config(Ref<GASInterpreterConfig>());
}

GASInterpreter::~GASInterpreter() = default;

void GASInterpreter::initialize_with_config(const Ref<GASInterpreterConfig> &config) {
	if (config.is_valid()) {
		config->freeze();
		profiler = config->get_profiler();
	} else {
		profiler = Ref<GASProfiler>();
	}
	engine = std::make_unique<gas::Engine>(config_to_snapshot(config));
	init_result = gasapi::make_result(engine->get_init_result());
}

Ref<GASInterpreter> GASInterpreter::create(const Ref<GASInterpreterConfig> &config) {
	Ref<GASInterpreter> instance;
	instance.instantiate();
	instance->initialize_with_config(config);
	return instance;
}

bool GASInterpreter::enqueue(const String &source, int64_t priority) {
	return engine->enqueue(source, priority);
}

bool GASInterpreter::enqueue_blocks(const String &source, int64_t base_priority) {
	return engine->enqueue_blocks(source, base_priority);
}

bool GASInterpreter::enqueue_file(const String &path, int64_t base_priority) {
	return engine->enqueue_file(path, base_priority);
}

Ref<GASResult> GASInterpreter::flush() {
	Ref<GASResult> result = gasapi::make_result(engine->flush());
	if (!result->get_ok()) {
		emit_signal("evaluation_failed", result);
	}
	return result;
}

void GASInterpreter::set_variable(const String &name, const Variant &value) {
	engine->set_variable(name, value);
}

Variant GASInterpreter::get_variable(const String &name) const {
	return engine->get_variable(name);
}

bool GASInterpreter::has_variable(const String &name) const {
	return engine->has_variable(name);
}

void GASInterpreter::clear_variables() {
	engine->clear_variables();
}

void GASInterpreter::clear_queue() {
	engine->clear_queue();
}

void GASInterpreter::clear_functions() {
	engine->clear_functions();
}

void GASInterpreter::register_function(const String &name, const Callable &callable) {
	ERR_FAIL_COND_MSG(name.is_empty(), "GASInterpreter.register_function: name cannot be empty.");
	ERR_FAIL_COND_MSG(!callable.is_valid(), "GASInterpreter.register_function: callable is not valid.");
	engine->register_function(name, callable);
}

void GASInterpreter::register_functions(const Dictionary &entries) {
	const Array keys = entries.keys();
	for (int64_t i = 0; i < keys.size(); ++i) {
		const Variant key = keys[i];
		const Variant value = entries[key];
		ERR_FAIL_COND_MSG(key.get_type() != Variant::STRING, "GASInterpreter.register_functions: keys must be strings.");
		ERR_FAIL_COND_MSG(value.get_type() != Variant::CALLABLE, "GASInterpreter.register_functions: values must be Callables.");
		const Callable callable = value;
		ERR_FAIL_COND_MSG(!callable.is_valid(), "GASInterpreter.register_functions: callable is not valid.");
		engine->register_function(key, callable);
	}
}

bool GASInterpreter::has_function(const String &name) const {
	return engine->has_function(name);
}

Ref<GASResult> GASInterpreter::reload_libraries() {
	return gasapi::make_result(engine->reload_libraries());
}

Ref<GASProfiler> GASInterpreter::get_profiler() const {
	return profiler;
}

int64_t GASInterpreter::get_symbol_count() const {
	return engine->symbol_count();
}

void GASInterpreter::clear_cache() {
	engine->clear_cache();
}

Ref<GASResult> GASInterpreter::get_init_result() const {
	return init_result;
}

void GASInterpreter::_bind_methods() {
	ClassDB::bind_static_method("GASInterpreter", D_METHOD("create", "config"), &GASInterpreter::create);
	ClassDB::bind_method(D_METHOD("enqueue", "source", "priority"), &GASInterpreter::enqueue, DEFVAL(0));
	ClassDB::bind_method(D_METHOD("enqueue_blocks", "source", "base_priority"), &GASInterpreter::enqueue_blocks, DEFVAL(0));
	ClassDB::bind_method(D_METHOD("enqueue_file", "path", "base_priority"), &GASInterpreter::enqueue_file, DEFVAL(0));
	ClassDB::bind_method(D_METHOD("flush"), &GASInterpreter::flush);
	ClassDB::bind_method(D_METHOD("set_variable", "name", "value"), &GASInterpreter::set_variable);
	ClassDB::bind_method(D_METHOD("get_variable", "name"), &GASInterpreter::get_variable);
	ClassDB::bind_method(D_METHOD("has_variable", "name"), &GASInterpreter::has_variable);
	ClassDB::bind_method(D_METHOD("clear_variables"), &GASInterpreter::clear_variables);
	ClassDB::bind_method(D_METHOD("clear_queue"), &GASInterpreter::clear_queue);
	ClassDB::bind_method(D_METHOD("clear_functions"), &GASInterpreter::clear_functions);
	ClassDB::bind_method(D_METHOD("register_function", "name", "callable"), &GASInterpreter::register_function);
	ClassDB::bind_method(D_METHOD("register_functions", "entries"), &GASInterpreter::register_functions);
	ClassDB::bind_method(D_METHOD("has_function", "name"), &GASInterpreter::has_function);
	ClassDB::bind_method(D_METHOD("reload_libraries"), &GASInterpreter::reload_libraries);
	ClassDB::bind_method(D_METHOD("get_profiler"), &GASInterpreter::get_profiler);
	ClassDB::bind_method(D_METHOD("get_symbol_count"), &GASInterpreter::get_symbol_count);
	ClassDB::bind_method(D_METHOD("clear_cache"), &GASInterpreter::clear_cache);
	ClassDB::bind_method(D_METHOD("get_init_result"), &GASInterpreter::get_init_result);

	ADD_SIGNAL(MethodInfo("evaluation_failed", PropertyInfo(Variant::OBJECT, "result", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT, "GASResult")));
}

} // namespace godot
