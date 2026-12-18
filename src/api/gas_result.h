#pragma once

#include "api/gas_error.h"

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/variant.hpp>

namespace godot {

class GASResult : public RefCounted {
	GDCLASS(GASResult, RefCounted);

public:
	GASResult() = default;

	bool get_ok() const { return ok; }
	void set_ok(bool p_ok) { ok = p_ok; }
	Variant get_value() const { return value; }
	void set_value(const Variant &p_value) { value = p_value; }
	Array get_errors() const { return errors; }
	void set_errors(const Array &p_errors) { errors = p_errors; }
	Array get_warnings() const { return warnings; }
	void set_warnings(const Array &p_warnings) { warnings = p_warnings; }
	Dictionary get_symbol_table() const { return symbol_table; }
	void set_symbol_table(const Dictionary &p_symbol_table) { symbol_table = p_symbol_table; }

	Ref<GASError> first_error() const;
	Ref<GASError> first_warning() const;

protected:
	static void _bind_methods();

private:
	bool ok = false;
	Variant value;
	Array errors;
	Array warnings;
	Dictionary symbol_table;
};

} // namespace godot
