#pragma once

#include "api/gas_profiler.h"
#include "api/gas_result.h"
#include "api/gas_interpreter_config.h"

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/variant.hpp>

#include <memory>

namespace gas {
class Engine;
}

namespace godot {

class GASInterpreter : public RefCounted {
	GDCLASS(GASInterpreter, RefCounted);

public:
	GASInterpreter();
	~GASInterpreter();

	static Ref<GASInterpreter> create(const Ref<GASInterpreterConfig> &config);

	bool enqueue(const String &source, int64_t priority = 0);
	bool enqueue_blocks(const String &source, int64_t base_priority = 0);
	bool enqueue_file(const String &path, int64_t base_priority = 0);
	Ref<GASResult> flush();

	void set_variable(const String &name, const Variant &value);
	Variant get_variable(const String &name) const;
	bool has_variable(const String &name) const;
	void clear_variables();
	void clear_queue();
	void clear_functions();

	void register_function(const String &name, const Callable &callable);
	void register_functions(const Dictionary &entries);
	bool has_function(const String &name) const;

	Ref<GASResult> reload_libraries();
	Ref<GASProfiler> get_profiler() const;
	int64_t get_symbol_count() const;
	void clear_cache();
	Ref<GASResult> get_init_result() const;

protected:
	static void _bind_methods();

private:
	std::unique_ptr<gas::Engine> engine;
	Ref<GASResult> init_result;
	Ref<GASProfiler> profiler;

	void initialize_with_config(const Ref<GASInterpreterConfig> &config);
};

} // namespace godot
