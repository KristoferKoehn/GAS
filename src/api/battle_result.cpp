#include "api/battle_result.h"

namespace godot {

bool BattleResult::get_ok() const {
	return gas_result.is_valid() && gas_result->get_ok();
}

Dictionary BattleResult::get_symbols() const {
	if (gas_result.is_null()) {
		return Dictionary();
	}
	return gas_result->get_symbol_table();
}

Array BattleResult::get_errors() const {
	if (gas_result.is_null()) {
		return Array();
	}
	return gas_result->get_errors();
}

Array BattleResult::get_warnings() const {
	if (gas_result.is_null()) {
		return Array();
	}
	return gas_result->get_warnings();
}

void BattleResult::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_gas_result", "result"), &BattleResult::set_gas_result);
	ClassDB::bind_method(D_METHOD("get_gas_result"), &BattleResult::get_gas_result);
	ClassDB::bind_method(D_METHOD("get_ok"), &BattleResult::get_ok);
	ClassDB::bind_method(D_METHOD("get_symbols"), &BattleResult::get_symbols);
	ClassDB::bind_method(D_METHOD("get_errors"), &BattleResult::get_errors);
	ClassDB::bind_method(D_METHOD("get_warnings"), &BattleResult::get_warnings);

	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "gas_result", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT, "GASResult"), "set_gas_result", "get_gas_result");
}

} // namespace godot
