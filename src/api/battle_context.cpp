#include "api/battle_context.h"

#include "api/convert.h"
#include "core/types.h"

#include <godot_cpp/core/memory.hpp>
#include <godot_cpp/variant/callable_custom.hpp>
#include <godot_cpp/variant/string_name.hpp>

#include <functional>

namespace godot {

namespace {

class EntityStatCallable : public CallableCustom {
public:
	explicit EntityStatCallable(const Ref<Entity> &p_entity) :
			entity(p_entity) {}

	uint32_t hash() const override {
		return static_cast<uint32_t>(entity.is_valid() ? entity->get_instance_id() : 0);
	}

	String get_as_text() const override {
		return "<EntityStatCallable>";
	}

	static bool compare_equal(const CallableCustom *a, const CallableCustom *b) {
		return a == b;
	}

	static bool compare_less(const CallableCustom *a, const CallableCustom *b) {
		return std::less<const CallableCustom *>()(a, b);
	}

	CompareEqualFunc get_compare_equal_func() const override {
		return &EntityStatCallable::compare_equal;
	}

	CompareLessFunc get_compare_less_func() const override {
		return &EntityStatCallable::compare_less;
	}

	ObjectID get_object() const override {
		return entity.is_valid() ? ObjectID(entity->get_instance_id()) : ObjectID();
	}

	int get_argument_count(bool &r_is_valid) const override {
		r_is_valid = true;
		return 1;
	}

	void call(const Variant **p_arguments, int p_argcount, Variant &r_return_value, GDExtensionCallError &r_call_error) const override {
		if (p_argcount != 1 || p_arguments == nullptr || p_arguments[0] == nullptr) {
			r_return_value = Variant();
			r_call_error.error = GDEXTENSION_CALL_ERROR_INVALID_ARGUMENT;
			r_call_error.argument = 0;
			r_call_error.expected = Variant::STRING;
			return;
		}
		const Variant argument = *p_arguments[0];
		if (argument.get_type() != Variant::STRING && argument.get_type() != Variant::STRING_NAME) {
			r_return_value = Variant();
			r_call_error.error = GDEXTENSION_CALL_ERROR_INVALID_ARGUMENT;
			r_call_error.argument = 0;
			r_call_error.expected = Variant::STRING;
			return;
		}
		r_return_value = entity.is_valid() ? entity->get_stat(String(argument)) : Variant(0);
		r_call_error.error = GDEXTENSION_CALL_OK;
	}

private:
	Ref<Entity> entity;
};

} // namespace

Ref<BattleContext> BattleContext::create(const Ref<Entity> &p_attacker, const Ref<Entity> &p_defender, const Ref<BattleConfiguration> &p_configuration, const Ref<GASInterpreter> &p_interpreter) {
	Ref<BattleContext> context;
	context.instantiate();
	context->set_attacker(p_attacker);
	context->set_defender(p_defender);
	context->set_configuration(p_configuration);
	context->set_interpreter(p_interpreter);
	return context;
}

bool BattleContext::seed_variables(const Dictionary &mapping, const Ref<Entity> &entity) {
	const Array keys = mapping.keys();
	for (int64_t i = 0; i < keys.size(); ++i) {
		const Variant key = keys[i];
		const Variant variable = mapping[key];
		if (key.get_type() != Variant::STRING || (variable.get_type() != Variant::STRING && variable.get_type() != Variant::STRING_NAME)) {
			continue;
		}
		interpreter->set_variable(String(variable), entity->get_stat(String(key)));
	}
	return true;
}

void BattleContext::register_role_functions() {
	const Dictionary functions = configuration->get_functions();
	const Array keys = functions.keys();
	for (int64_t i = 0; i < keys.size(); ++i) {
		const Variant key = keys[i];
		const Variant role_value = functions[key];
		if (key.get_type() != Variant::STRING || role_value.get_type() != Variant::INT) {
			continue;
		}
		const int64_t role = static_cast<int64_t>(role_value);
		if (role == static_cast<int64_t>(BattleConfiguration::Role::ATTACKER)) {
			interpreter->register_function(String(key), Callable(memnew(EntityStatCallable(attacker))));
		} else if (role == static_cast<int64_t>(BattleConfiguration::Role::DEFENDER)) {
			interpreter->register_function(String(key), Callable(memnew(EntityStatCallable(defender))));
		}
	}
}

bool BattleContext::enqueue_statements() {
	bool ok = true;
	const Array entities = Array::make(attacker, defender);
	for (int64_t i = 0; i < entities.size(); ++i) {
		const Ref<Entity> entity = entities[i];
		if (entity.is_null()) {
			continue;
		}
		const Array statements = entity->get_statements();
		for (int64_t statement_index = 0; statement_index < statements.size(); ++statement_index) {
			const Variant statement_value = statements[statement_index];
			if (statement_value.get_type() != Variant::STRING) {
				ok = false;
				continue;
			}
			if (!interpreter->enqueue_blocks(String(statement_value), configuration->get_statement_base_priority())) {
				ok = false;
			}
		}
	}
	return ok;
}

bool BattleContext::enqueue_calculator() {
	const String path = configuration->get_calculator_path();
	if (path.strip_edges().is_empty()) {
		return true;
	}
	return interpreter->enqueue_file(path, configuration->get_calculator_base_priority());
}

Ref<BattleResult> BattleContext::run() {
	Ref<BattleResult> battle_result;
	battle_result.instantiate();

	if (attacker.is_null() || defender.is_null() || configuration.is_null() || interpreter.is_null()) {
		gas::ResultData failure;
		failure.ok = false;
		gas::add_error(failure.errors, gas::ErrorCode::INVALID_ARGUMENT,
				"BattleContext requires attacker, defender, configuration and interpreter.");
		battle_result->set_gas_result(gasapi::make_result(failure));
		return battle_result;
	}

	interpreter->clear_variables();
	interpreter->clear_queue();
	interpreter->clear_functions();

	seed_variables(configuration->get_attacker_stats(), attacker);
	seed_variables(configuration->get_defender_stats(), defender);
	register_role_functions();

	// Statements are enqueued first so that the calculator follows them for
	// equal priorities, matching the documented pipeline order.
	enqueue_statements();
	enqueue_calculator();

	battle_result->set_gas_result(interpreter->flush());
	return battle_result;
}

void BattleContext::_bind_methods() {
	ClassDB::bind_static_method("BattleContext", D_METHOD("create", "attacker", "defender", "configuration", "interpreter"), &BattleContext::create);
	ClassDB::bind_method(D_METHOD("set_attacker", "attacker"), &BattleContext::set_attacker);
	ClassDB::bind_method(D_METHOD("get_attacker"), &BattleContext::get_attacker);
	ClassDB::bind_method(D_METHOD("set_defender", "defender"), &BattleContext::set_defender);
	ClassDB::bind_method(D_METHOD("get_defender"), &BattleContext::get_defender);
	ClassDB::bind_method(D_METHOD("set_configuration", "configuration"), &BattleContext::set_configuration);
	ClassDB::bind_method(D_METHOD("get_configuration"), &BattleContext::get_configuration);
	ClassDB::bind_method(D_METHOD("set_interpreter", "interpreter"), &BattleContext::set_interpreter);
	ClassDB::bind_method(D_METHOD("get_interpreter"), &BattleContext::get_interpreter);
	ClassDB::bind_method(D_METHOD("run"), &BattleContext::run);

	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "attacker", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT, "Entity"), "set_attacker", "get_attacker");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "defender", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT, "Entity"), "set_defender", "get_defender");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "configuration", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT, "BattleConfiguration"), "set_configuration", "get_configuration");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "interpreter", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT, "GASInterpreter"), "set_interpreter", "get_interpreter");
}

} // namespace godot
