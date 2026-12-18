#include "api/gas_error.h"

namespace godot {

namespace {

const char *error_code_name(int code) {
	switch (code) {
		case 0:
			return "LEXICAL";
		case 1:
			return "PARSE";
		case 2:
			return "EVALUATION";
		case 3:
			return "IO";
		case 4:
			return "FUNCTION_NOT_FOUND";
		case 5:
			return "DIVISION_BY_ZERO";
		case 6:
			return "INVALID_ARGUMENT";
		default:
			return "UNKNOWN";
	}
}

} // namespace

String GASError::_to_string() const {
	String text = String("GASError(") + error_code_name(code) + ": " + message;
	if (line > 0) {
		text += " at " + String::num_int64(line) + ":" + String::num_int64(column);
	}
	if (!file.is_empty()) {
		text += " [" + file + "]";
	}
	text += ")";
	return text;
}

void GASError::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_code", "code"), &GASError::set_code);
	ClassDB::bind_method(D_METHOD("get_code"), &GASError::get_code);
	ClassDB::bind_method(D_METHOD("set_message", "message"), &GASError::set_message);
	ClassDB::bind_method(D_METHOD("get_message"), &GASError::get_message);
	ClassDB::bind_method(D_METHOD("set_line", "line"), &GASError::set_line);
	ClassDB::bind_method(D_METHOD("get_line"), &GASError::get_line);
	ClassDB::bind_method(D_METHOD("set_column", "column"), &GASError::set_column);
	ClassDB::bind_method(D_METHOD("get_column"), &GASError::get_column);
	ClassDB::bind_method(D_METHOD("set_source", "source"), &GASError::set_source);
	ClassDB::bind_method(D_METHOD("get_source"), &GASError::get_source);
	ClassDB::bind_method(D_METHOD("set_file", "file"), &GASError::set_file);
	ClassDB::bind_method(D_METHOD("get_file"), &GASError::get_file);

	ADD_PROPERTY(PropertyInfo(Variant::INT, "code", PROPERTY_HINT_ENUM, "LEXICAL,PARSE,EVALUATION,IO,FUNCTION_NOT_FOUND,DIVISION_BY_ZERO,INVALID_ARGUMENT"), "set_code", "get_code");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "message"), "set_message", "get_message");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "line"), "set_line", "get_line");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "column"), "set_column", "get_column");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "source"), "set_source", "get_source");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "file"), "set_file", "get_file");

	BIND_ENUM_CONSTANT(LEXICAL);
	BIND_ENUM_CONSTANT(PARSE);
	BIND_ENUM_CONSTANT(EVALUATION);
	BIND_ENUM_CONSTANT(IO);
	BIND_ENUM_CONSTANT(FUNCTION_NOT_FOUND);
	BIND_ENUM_CONSTANT(DIVISION_BY_ZERO);
	BIND_ENUM_CONSTANT(INVALID_ARGUMENT);
}

} // namespace godot
