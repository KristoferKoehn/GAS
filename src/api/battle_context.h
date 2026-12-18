#pragma once

#include "api/battle_configuration.h"
#include "api/battle_result.h"
#include "api/entity.h"
#include "api/gas_interpreter.h"

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>

namespace godot {

class BattleContext : public RefCounted {
	GDCLASS(BattleContext, RefCounted);

public:
	BattleContext() = default;

	static Ref<BattleContext> create(const Ref<Entity> &attacker, const Ref<Entity> &defender, const Ref<BattleConfiguration> &configuration, const Ref<GASInterpreter> &interpreter);

	Ref<Entity> get_attacker() const { return attacker; }
	void set_attacker(const Ref<Entity> &p_attacker) { attacker = p_attacker; }
	Ref<Entity> get_defender() const { return defender; }
	void set_defender(const Ref<Entity> &p_defender) { defender = p_defender; }
	Ref<BattleConfiguration> get_configuration() const { return configuration; }
	void set_configuration(const Ref<BattleConfiguration> &p_configuration) { configuration = p_configuration; }
	Ref<GASInterpreter> get_interpreter() const { return interpreter; }
	void set_interpreter(const Ref<GASInterpreter> &p_interpreter) { interpreter = p_interpreter; }

	Ref<BattleResult> run();

protected:
	static void _bind_methods();

private:
	Ref<Entity> attacker;
	Ref<Entity> defender;
	Ref<BattleConfiguration> configuration;
	Ref<GASInterpreter> interpreter;

	bool seed_variables(const Dictionary &mapping, const Ref<Entity> &entity);
	void register_role_functions();
	bool enqueue_statements();
	bool enqueue_calculator();
};

} // namespace godot
