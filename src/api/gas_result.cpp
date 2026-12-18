#include "api/gas_result.h"

namespace godot {

Ref<GASError> GASResult::first_error() const {
	if (errors.is_empty()) {
		return Ref<GASError>();
	}
	Ref<GASError> error = errors[0];
	return error;
}

Ref<GASError> GASResult::first_warning() const {
	if (warnings.is_empty()) {
		return Ref<GASError>();
	}
	Ref<GASError> warning = warnings[0];
	return warning;
}

void GASResult::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_ok", "ok"), &GASResult::set_ok);
	ClassDB::bind_method(D_METHOD("get_ok"), &GASResult::get_ok);
	ClassDB::bind_method(D_METHOD("set_value", "value"), &GASResult::set_value);
	ClassDB::bind_method(D_METHOD("get_value"), &GASResult::get_value);
	ClassDB::bind_method(D_METHOD("set_errors", "errors"), &GASResult::set_errors);
	ClassDB::bind_method(D_METHOD("get_errors"), &GASResult::get_errors);
	ClassDB::bind_method(D_METHOD("set_warnings", "warnings"), &GASResult::set_warnings);
	ClassDB::bind_method(D_METHOD("get_warnings"), &GASResult::get_warnings);
	ClassDB::bind_method(D_METHOD("set_symbol_table", "symbol_table"), &GASResult::set_symbol_table);
	ClassDB::bind_method(D_METHOD("get_symbol_table"), &GASResult::get_symbol_table);
	ClassDB::bind_method(D_METHOD("first_error"), &GASResult::first_error);
	ClassDB::bind_method(D_METHOD("first_warning"), &GASResult::first_warning);

	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "ok"), "set_ok", "get_ok");
	ADD_PROPERTY(PropertyInfo(Variant::NIL, "value", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT | PROPERTY_USAGE_NIL_IS_VARIANT), "set_value", "get_value");
	ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "errors"), "set_errors", "get_errors");
	ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "warnings"), "set_warnings", "get_warnings");
	ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "symbol_table"), "set_symbol_table", "get_symbol_table");
}

} // namespace godot
