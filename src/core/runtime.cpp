#include "core/runtime.h"

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include <algorithm>

namespace gas {

namespace {

// Captures the same metadata that the old per-call validator inspected, but
// only once per registered function. Returns null when metadata is
// unavailable, in which case the callable is trusted as before.
std::shared_ptr<CallableValidation> build_validation(const Callable &callable) {
	if (!callable.is_valid()) {
		return std::shared_ptr<CallableValidation>();
	}
	if (callable.get_bound_arguments_count() != 0 || callable.get_unbound_arguments_count() != 0) {
		return std::shared_ptr<CallableValidation>();
	}
	Object *object = callable.get_object();
	if (object == nullptr) {
		return std::shared_ptr<CallableValidation>();
	}

	const StringName method_name = callable.get_method();
	const TypedArray<Dictionary> methods = object->get_method_list();
	for (int64_t i = 0; i < methods.size(); ++i) {
		const Dictionary method = methods[i];
		const Variant name_value = method.get("name", Variant());
		if (name_value.get_type() != Variant::STRING && name_value.get_type() != Variant::STRING_NAME) {
			continue;
		}
		if (String(name_value) != String(method_name)) {
			continue;
		}

		Variant args_value = method.get("args", Variant());
		if (args_value.get_type() != Variant::ARRAY) {
			return std::shared_ptr<CallableValidation>();
		}
		const Array args_info = args_value;
		int64_t default_count = 0;
		Variant defaults_value = method.get("default_args", Variant());
		if (defaults_value.get_type() == Variant::ARRAY) {
			const Array defaults = defaults_value;
			default_count = defaults.size();
		}
		Variant flags_value = method.get("flags", Variant(0));
		const int64_t flags = flags_value.get_type() == Variant::INT ? static_cast<int64_t>(flags_value) : 0;

		std::shared_ptr<CallableValidation> validation = std::make_shared<CallableValidation>();
		validation->applicable = true;
		validation->total_args = args_info.size();
		validation->minimum_args = std::max<int64_t>(0, validation->total_args - default_count);
		validation->vararg = (flags & 16) != 0; // METHOD_FLAG_VARARG
		validation->arguments.reserve(static_cast<size_t>(validation->total_args));

		for (int64_t argument_index = 0; argument_index < validation->total_args; ++argument_index) {
			CallableValidation::Argument argument;
			Variant arg_info_value = args_info[argument_index];
			if (arg_info_value.get_type() == Variant::DICTIONARY) {
				const Dictionary arg_info = arg_info_value;
				Variant type_value = arg_info.get("type", Variant());
				if (type_value.get_type() == Variant::INT) {
					const int type_int = static_cast<int>(static_cast<int64_t>(type_value));
					if (type_int >= 0 && type_int <= Variant::VARIANT_MAX) {
						argument.expected_type = static_cast<Variant::Type>(type_int);
					}
				}
				Variant class_name_value = arg_info.get("class_name", Variant());
				if (class_name_value.get_type() == Variant::STRING || class_name_value.get_type() == Variant::STRING_NAME) {
					argument.class_name = String(class_name_value);
				}
			}
			validation->arguments.push_back(argument);
		}
		return validation;
	}
	return std::shared_ptr<CallableValidation>();
}

} // namespace

Variant Environment::get(const String &name) const {
	if (variables_.has(name)) {
		return variables_[name];
	}
	return Variant();
}

bool Environment::has(const String &name) const {
	return variables_.has(name);
}

void Environment::set(const String &name, const Variant &value) {
	variables_[name] = value;
}

void Environment::clear() {
	variables_.clear();
}

int64_t Environment::size() const {
	return variables_.size();
}

Dictionary Environment::snapshot() const {
	return snapshot_variables(variables_);
}

FunctionRegistry::Entry FunctionRegistry::make_entry(const Callable &callable) {
	Entry entry;
	entry.callable = callable;
	entry.validation = build_validation(callable);
	return entry;
}

void FunctionRegistry::register_explicit(const String &name, const Callable &callable) {
	explicit_functions[string_to_utf8(name)] = make_entry(callable);
}

void FunctionRegistry::clear_explicit() {
	explicit_functions.clear();
}

void FunctionRegistry::clear_library() {
	library_functions.clear();
}

void FunctionRegistry::clear() {
	explicit_functions.clear();
	library_functions.clear();
}

bool FunctionRegistry::has_explicit(const String &name) const {
	return explicit_functions.find(string_to_utf8(name)) != explicit_functions.end();
}

bool FunctionRegistry::has_library(const String &name) const {
	return library_functions.find(string_to_utf8(name)) != library_functions.end();
}

Callable FunctionRegistry::resolve(const String &name, int function_mode) const {
	return resolve_function(name, function_mode).callable;
}

ResolvedFunction FunctionRegistry::resolve_function(const String &name, int function_mode) const {
	const std::string key = string_to_utf8(name);
	const Entry *entry = nullptr;
	switch (function_mode) {
		case FUNCTION_MODE_REGISTRY_ONLY: {
			const auto it = explicit_functions.find(key);
			entry = it != explicit_functions.end() ? &it->second : nullptr;
			break;
		}
		case FUNCTION_MODE_LIBRARY_ONLY: {
			const auto it = library_functions.find(key);
			entry = it != library_functions.end() ? &it->second : nullptr;
			break;
		}
		case FUNCTION_MODE_REGISTRY_AND_LIBRARY: {
			const auto explicit_it = explicit_functions.find(key);
			if (explicit_it != explicit_functions.end()) {
				entry = &explicit_it->second;
			} else {
				const auto library_it = library_functions.find(key);
				entry = library_it != library_functions.end() ? &library_it->second : nullptr;
			}
			break;
		}
		default:
			break;
	}
	if (entry == nullptr) {
		return ResolvedFunction();
	}
	ResolvedFunction resolved;
	resolved.callable = entry->callable;
	resolved.validation = entry->validation;
	return resolved;
}

LibraryAddResult FunctionRegistry::add_library_entry(const String &name, const Callable &callable, int conflict_mode) {
	const std::string key = string_to_utf8(name);
	const auto explicit_it = explicit_functions.find(key);
	if (explicit_it != explicit_functions.end()) {
		if (conflict_mode == CONFLICT_LIBRARY_WINS) {
			explicit_functions.erase(explicit_it);
		} else {
			return LibraryAddResult::BLOCKED_BY_EXPLICIT;
		}
	}
	if (library_functions.find(key) != library_functions.end()) {
		return LibraryAddResult::DUPLICATE_LIBRARY;
	}
	library_functions[key] = make_entry(callable);
	return LibraryAddResult::ADDED;
}

} // namespace gas
