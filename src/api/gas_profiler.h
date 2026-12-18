#pragma once

#include "api/gas_profiler_snapshot.h"
#include "core/types.h"

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>

#include <memory>

namespace godot {

class GASProfiler : public RefCounted {
	GDCLASS(GASProfiler, RefCounted);

public:
	GASProfiler();

	std::shared_ptr<gas::ProfilerState> get_state() const { return state; }

	int64_t get_ast_cache_hits() const { return state->ast_cache_hits; }
	int64_t get_ast_cache_misses() const { return state->ast_cache_misses; }
	int64_t get_file_cache_hits() const { return state->file_cache_hits; }
	int64_t get_file_cache_misses() const { return state->file_cache_misses; }
	int64_t get_parse_count() const { return state->parse_count; }
	int64_t get_parse_usec() const { return state->parse_usec; }
	int64_t get_evaluate_count() const { return state->evaluate_count; }
	int64_t get_evaluate_usec() const { return state->evaluate_usec; }
	int64_t get_enqueue_count() const { return state->enqueue_count; }
	int64_t get_enqueue_usec() const { return state->enqueue_usec; }
	int64_t get_flush_count() const { return state->flush_count; }
	int64_t get_flush_usec() const { return state->flush_usec; }
	int64_t get_error_count() const { return state->error_count; }
	int64_t get_warning_count() const { return state->warning_count; }
	int64_t get_max_queue_depth() const { return state->max_queue_depth; }
	int64_t get_symbol_count() const { return state->symbol_count; }
	int64_t get_ast_cache_size() const { return state->ast_cache_size; }
	int64_t get_file_cache_size() const { return state->file_cache_size; }

	void reset();
	Ref<GASProfilerSnapshot> snapshot() const;

protected:
	static void _bind_methods();

private:
	std::shared_ptr<gas::ProfilerState> state;
};

} // namespace godot
