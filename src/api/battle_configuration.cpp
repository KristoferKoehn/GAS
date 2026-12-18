#include "api/battle_configuration.h"

namespace godot {

void BattleConfiguration::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_calculator_path", "path"), &BattleConfiguration::set_calculator_path);
	ClassDB::bind_method(D_METHOD("get_calculator_path"), &BattleConfiguration::get_calculator_path);
	ClassDB::bind_method(D_METHOD("set_attacker_stats", "stats"), &BattleConfiguration::set_attacker_stats);
	ClassDB::bind_method(D_METHOD("get_attacker_stats"), &BattleConfiguration::get_attacker_stats);
	ClassDB::bind_method(D_METHOD("set_defender_stats", "stats"), &BattleConfiguration::set_defender_stats);
	ClassDB::bind_method(D_METHOD("get_defender_stats"), &BattleConfiguration::get_defender_stats);
	ClassDB::bind_method(D_METHOD("set_functions", "functions"), &BattleConfiguration::set_functions);
	ClassDB::bind_method(D_METHOD("get_functions"), &BattleConfiguration::get_functions);
	ClassDB::bind_method(D_METHOD("set_calculator_base_priority", "priority"), &BattleConfiguration::set_calculator_base_priority);
	ClassDB::bind_method(D_METHOD("get_calculator_base_priority"), &BattleConfiguration::get_calculator_base_priority);
	ClassDB::bind_method(D_METHOD("set_statement_base_priority", "priority"), &BattleConfiguration::set_statement_base_priority);
	ClassDB::bind_method(D_METHOD("get_statement_base_priority"), &BattleConfiguration::get_statement_base_priority);

	ADD_PROPERTY(PropertyInfo(Variant::STRING, "calculator_path"), "set_calculator_path", "get_calculator_path");
	ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "attacker_stats"), "set_attacker_stats", "get_attacker_stats");
	ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "defender_stats"), "set_defender_stats", "get_defender_stats");
	ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "functions"), "set_functions", "get_functions");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "calculator_base_priority"), "set_calculator_base_priority", "get_calculator_base_priority");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "statement_base_priority"), "set_statement_base_priority", "get_statement_base_priority");

	BIND_ENUM_CONSTANT(ATTACKER);
	BIND_ENUM_CONSTANT(DEFENDER);
}

} // namespace godot
