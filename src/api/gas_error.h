#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {

class GASError : public RefCounted {
	GDCLASS(GASError, RefCounted);

public:
	enum Code {
		LEXICAL = 0,
		PARSE = 1,
		EVALUATION = 2,
		IO = 3,
		FUNCTION_NOT_FOUND = 4,
		DIVISION_BY_ZERO = 5,
		INVALID_ARGUMENT = 6,
	};

	GASError() = default;

	int get_code() const { return code; }
	void set_code(int p_code) { code = p_code; }
	String get_message() const { return message; }
	void set_message(const String &p_message) { message = p_message; }
	int get_line() const { return line; }
	void set_line(int p_line) { line = p_line; }
	int get_column() const { return column; }
	void set_column(int p_column) { column = p_column; }
	String get_source() const { return source; }
	void set_source(const String &p_source) { source = p_source; }
	String get_file() const { return file; }
	void set_file(const String &p_file) { file = p_file; }

	String _to_string() const;

protected:
	static void _bind_methods();

private:
	int code = static_cast<int>(Code::EVALUATION);
	String message;
	int line = 0;
	int column = 0;
	String source;
	String file;
};

} // namespace godot

VARIANT_ENUM_CAST(godot::GASError::Code);
