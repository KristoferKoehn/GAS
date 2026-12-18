#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/variant.hpp>

namespace godot {

class Entity : public RefCounted {
	GDCLASS(Entity, RefCounted);

public:
	Entity() = default;

	static Ref<Entity> create(const String &name, const Dictionary &stats, const Array &statements);

	String get_entity_name() const { return entity_name; }
	void set_entity_name(const String &p_name) { entity_name = p_name; }
	Dictionary get_stats() const { return stats; }
	void set_stats(const Dictionary &p_stats) { stats = p_stats; }
	Array get_statements() const { return statements; }
	void set_statements(const Array &p_statements) { statements = p_statements; }

	bool has_stat(const String &key) const;
	Variant get_stat(const String &key, const Variant &default_value = Variant(0)) const;

protected:
	static void _bind_methods();

private:
	String entity_name;
	Dictionary stats;
	Array statements;
};

} // namespace godot
