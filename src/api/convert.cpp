#include "api/convert.h"

namespace gasapi {

godot::Ref<godot::GASError> make_error(const gas::Error &error) {
	godot::Ref<godot::GASError> result;
	result.instantiate();
	result->set_code(static_cast<int>(error.code));
	result->set_message(error.message);
	result->set_line(error.line);
	result->set_column(error.column);
	result->set_source(error.source);
	result->set_file(error.file);
	return result;
}

godot::Array make_errors(const std::vector<gas::Error> &errors) {
	godot::Array result;
	for (const gas::Error &error : errors) {
		result.push_back(make_error(error));
	}
	return result;
}

godot::Ref<godot::GASResult> make_result(const gas::ResultData &data) {
	godot::Ref<godot::GASResult> result;
	result.instantiate();
	result->set_ok(data.ok);
	result->set_value(data.value);
	result->set_errors(make_errors(data.errors));
	result->set_warnings(make_errors(data.warnings));
	result->set_symbol_table(data.symbols);
	return result;
}

} // namespace gasapi
