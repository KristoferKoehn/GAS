#include "api/entity.h"

namespace godot {

Ref<Entity> Entity::create(const String &name, const Dictionary &p_stats, const Array &p_statements) {
	Ref<Entity> entity;
	entity.instantiate();
	entity->set_entity_name(name);
	entity->set_stats(p_stats);
	entity->set_statements(p_statements);
	return entity;
}

bool Entity::has_stat(const String &key) const {
	return stats.has(key);
}

Variant Entity::get_stat(const String &key, const Variant &default_value) const {
	return stats.get(key, default_value);
}

void Entity::_bind_methods() {
	ClassDB::bind_static_method("Entity", D_METHOD("create", "name", "stats", "statements"), &Entity::create);
	ClassDB::bind_method(D_METHOD("set_entity_name", "name"), &Entity::set_entity_name);
	ClassDB::bind_method(D_METHOD("get_entity_name"), &Entity::get_entity_name);
	ClassDB::bind_method(D_METHOD("set_stats", "stats"), &Entity::set_stats);
	ClassDB::bind_method(D_METHOD("get_stats"), &Entity::get_stats);
	ClassDB::bind_method(D_METHOD("set_statements", "statements"), &Entity::set_statements);
	ClassDB::bind_method(D_METHOD("get_statements"), &Entity::get_statements);
	ClassDB::bind_method(D_METHOD("has_stat", "key"), &Entity::has_stat);
	ClassDB::bind_method(D_METHOD("get_stat", "key", "default_value"), &Entity::get_stat, DEFVAL(Variant(0)));

	ADD_PROPERTY(PropertyInfo(Variant::STRING, "entity_name"), "set_entity_name", "get_entity_name");
	ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "stats"), "set_stats", "get_stats");
	ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "statements"), "set_statements", "get_statements");
}

} // namespace godot
