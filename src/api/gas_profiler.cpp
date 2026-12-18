#include "api/gas_profiler.h"

namespace godot {

GASProfiler::GASProfiler() :
		state(std::make_shared<gas::ProfilerState>()) {}

void GASProfiler::reset() {
	state->reset();
}

Ref<GASProfilerSnapshot> GASProfiler::snapshot() const {
	Ref<GASProfilerSnapshot> result;
	result.instantiate();
	result->copy_from(*state);
	return result;
}

#define GAS_BIND_PROFILER_COUNTER(name) \
	ClassDB::bind_method(D_METHOD("get_" #name), &GASProfiler::get_##name); \
	ADD_PROPERTY(PropertyInfo(Variant::INT, #name), "", "get_" #name);

void GASProfiler::_bind_methods() {
	ClassDB::bind_method(D_METHOD("reset"), &GASProfiler::reset);
	ClassDB::bind_method(D_METHOD("snapshot"), &GASProfiler::snapshot);

	GAS_BIND_PROFILER_COUNTER(ast_cache_hits)
	GAS_BIND_PROFILER_COUNTER(ast_cache_misses)
	GAS_BIND_PROFILER_COUNTER(file_cache_hits)
	GAS_BIND_PROFILER_COUNTER(file_cache_misses)
	GAS_BIND_PROFILER_COUNTER(parse_count)
	GAS_BIND_PROFILER_COUNTER(parse_usec)
	GAS_BIND_PROFILER_COUNTER(evaluate_count)
	GAS_BIND_PROFILER_COUNTER(evaluate_usec)
	GAS_BIND_PROFILER_COUNTER(enqueue_count)
	GAS_BIND_PROFILER_COUNTER(enqueue_usec)
	GAS_BIND_PROFILER_COUNTER(flush_count)
	GAS_BIND_PROFILER_COUNTER(flush_usec)
	GAS_BIND_PROFILER_COUNTER(error_count)
	GAS_BIND_PROFILER_COUNTER(warning_count)
	GAS_BIND_PROFILER_COUNTER(max_queue_depth)
	GAS_BIND_PROFILER_COUNTER(symbol_count)
	GAS_BIND_PROFILER_COUNTER(ast_cache_size)
	GAS_BIND_PROFILER_COUNTER(file_cache_size)
}

#undef GAS_BIND_PROFILER_COUNTER

} // namespace godot
