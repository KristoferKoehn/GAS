#pragma once

#include "api/gas_result.h"

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>

namespace godot {

class BattleResult : public RefCounted {
	GDCLASS(BattleResult, RefCounted);

public:
	BattleResult() = default;

	Ref<GASResult> get_gas_result() const { return gas_result; }
	void set_gas_result(const Ref<GASResult> &p_result) { gas_result = p_result; }

	bool get_ok() const;
	Dictionary get_symbols() const;
	Array get_errors() const;
	Array get_warnings() const;

protected:
	static void _bind_methods();

private:
	Ref<GASResult> gas_result;
};

} // namespace godot
