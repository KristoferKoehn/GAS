#include "core/types.h"

#include <godot_cpp/variant/char_string.hpp>

#include <chrono>

namespace gas {

void ProfilerState::reset() {
	*this = ProfilerState();
}

std::string string_to_utf8(const String &value) {
	CharString utf8 = value.utf8();
	return std::string(utf8.get_data(), static_cast<size_t>(utf8.length()));
}

String string_from_utf8(const std::string &value) {
	return String::utf8(value.data(), static_cast<int64_t>(value.size()));
}

uint64_t hash_string(const String &value) {
	const std::string utf8 = string_to_utf8(value);
	uint64_t hash = 14695981039346656037ULL;
	for (unsigned char byte : utf8) {
		hash ^= static_cast<uint64_t>(byte);
		hash *= 1099511628211ULL;
	}
	return hash;
}

int64_t now_usec() {
	using namespace std::chrono;
	return duration_cast<microseconds>(steady_clock::now().time_since_epoch()).count();
}

Dictionary snapshot_variables(const Dictionary &variables) {
	Dictionary snapshot;
	const Array keys = variables.keys();
	for (int64_t i = 0; i < keys.size(); ++i) {
		const Variant key = keys[i];
		const Variant value = variables[key];
		if (value.get_type() == Variant::ARRAY) {
			Array array = value;
			snapshot[key] = array.duplicate(true);
		} else if (value.get_type() == Variant::DICTIONARY) {
			Dictionary dictionary = value;
			snapshot[key] = dictionary.duplicate(true);
		} else {
			snapshot[key] = value;
		}
	}
	return snapshot;
}

bool is_number(const Variant &value) {
	const Variant::Type type = value.get_type();
	return type == Variant::INT || type == Variant::FLOAT;
}

String value_type_label(const Variant &value) {
	switch (value.get_type()) {
		case Variant::NIL:
			return "null";
		case Variant::BOOL:
			return "boolean";
		case Variant::INT:
		case Variant::FLOAT:
			return "number";
		case Variant::STRING:
			return "string";
		case Variant::ARRAY:
			return "array";
		case Variant::DICTIONARY:
			return "dictionary";
		case Variant::CALLABLE:
			return "callable";
		case Variant::OBJECT:
			return "object";
		default:
			return Variant::get_type_name(value.get_type()).to_lower();
	}
}

} // namespace gas
