#include "api/gas_profiler_snapshot.h"

namespace godot {

void GASProfilerSnapshot::copy_from(const gas::ProfilerState &source) {
	ast_cache_hits = source.ast_cache_hits;
	ast_cache_misses = source.ast_cache_misses;
	file_cache_hits = source.file_cache_hits;
	file_cache_misses = source.file_cache_misses;
	parse_count = source.parse_count;
	parse_usec = source.parse_usec;
	evaluate_count = source.evaluate_count;
	evaluate_usec = source.evaluate_usec;
	enqueue_count = source.enqueue_count;
	enqueue_usec = source.enqueue_usec;
	flush_count = source.flush_count;
	flush_usec = source.flush_usec;
	error_count = source.error_count;
	warning_count = source.warning_count;
	max_queue_depth = source.max_queue_depth;
	symbol_count = source.symbol_count;
	ast_cache_size = source.ast_cache_size;
	file_cache_size = source.file_cache_size;
}

#define GAS_BIND_SNAPSHOT_COUNTER(name) \
	ClassDB::bind_method(D_METHOD("get_" #name), &GASProfilerSnapshot::get_##name); \
	ADD_PROPERTY(PropertyInfo(Variant::INT, #name), "", "get_" #name);

void GASProfilerSnapshot::_bind_methods() {
	GAS_BIND_SNAPSHOT_COUNTER(ast_cache_hits)
	GAS_BIND_SNAPSHOT_COUNTER(ast_cache_misses)
	GAS_BIND_SNAPSHOT_COUNTER(file_cache_hits)
	GAS_BIND_SNAPSHOT_COUNTER(file_cache_misses)
	GAS_BIND_SNAPSHOT_COUNTER(parse_count)
	GAS_BIND_SNAPSHOT_COUNTER(parse_usec)
	GAS_BIND_SNAPSHOT_COUNTER(evaluate_count)
	GAS_BIND_SNAPSHOT_COUNTER(evaluate_usec)
	GAS_BIND_SNAPSHOT_COUNTER(enqueue_count)
	GAS_BIND_SNAPSHOT_COUNTER(enqueue_usec)
	GAS_BIND_SNAPSHOT_COUNTER(flush_count)
	GAS_BIND_SNAPSHOT_COUNTER(flush_usec)
	GAS_BIND_SNAPSHOT_COUNTER(error_count)
	GAS_BIND_SNAPSHOT_COUNTER(warning_count)
	GAS_BIND_SNAPSHOT_COUNTER(max_queue_depth)
	GAS_BIND_SNAPSHOT_COUNTER(symbol_count)
	GAS_BIND_SNAPSHOT_COUNTER(ast_cache_size)
	GAS_BIND_SNAPSHOT_COUNTER(file_cache_size)
}

#undef GAS_BIND_SNAPSHOT_COUNTER

} // namespace godot
