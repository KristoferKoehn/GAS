#pragma once

#include "api/gas_error.h"
#include "api/gas_result.h"
#include "core/types.h"

#include <vector>

namespace gasapi {

godot::Ref<godot::GASError> make_error(const gas::Error &error);
godot::Array make_errors(const std::vector<gas::Error> &errors);
godot::Ref<godot::GASResult> make_result(const gas::ResultData &data);

} // namespace gasapi
