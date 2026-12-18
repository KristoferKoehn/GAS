#pragma once

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {

class BattleConfiguration : public Resource {
	GDCLASS(BattleConfiguration, Resource);

public:
	enum Role {
		ATTACKER = 0,
		DEFENDER = 1,
	};

	BattleConfiguration() = default;

	String get_calculator_path() const { return calculator_path; }
	void set_calculator_path(const String &p_path) { calculator_path = p_path; }
	Dictionary get_attacker_stats() const { return attacker_stats; }
	void set_attacker_stats(const Dictionary &p_stats) { attacker_stats = p_stats; }
	Dictionary get_defender_stats() const { return defender_stats; }
	void set_defender_stats(const Dictionary &p_stats) { defender_stats = p_stats; }
	Dictionary get_functions() const { return functions; }
	void set_functions(const Dictionary &p_functions) { functions = p_functions; }
	int get_calculator_base_priority() const { return calculator_base_priority; }
	void set_calculator_base_priority(int p_priority) { calculator_base_priority = p_priority; }
	int get_statement_base_priority() const { return statement_base_priority; }
	void set_statement_base_priority(int p_priority) { statement_base_priority = p_priority; }

protected:
	static void _bind_methods();

private:
	String calculator_path;
	Dictionary attacker_stats;
	Dictionary defender_stats;
	Dictionary functions;
	int calculator_base_priority = 0;
	int statement_base_priority = 0;
};

} // namespace godot

VARIANT_ENUM_CAST(godot::BattleConfiguration::Role);
