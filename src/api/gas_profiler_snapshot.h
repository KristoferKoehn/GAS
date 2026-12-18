#pragma once

#include "core/types.h"

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>

namespace godot {

class GASProfilerSnapshot : public RefCounted {
	GDCLASS(GASProfilerSnapshot, RefCounted);

public:
	GASProfilerSnapshot() = default;

	void copy_from(const gas::ProfilerState &source);

	int64_t get_ast_cache_hits() const { return ast_cache_hits; }
	int64_t get_ast_cache_misses() const { return ast_cache_misses; }
	int64_t get_file_cache_hits() const { return file_cache_hits; }
	int64_t get_file_cache_misses() const { return file_cache_misses; }
	int64_t get_parse_count() const { return parse_count; }
	int64_t get_parse_usec() const { return parse_usec; }
	int64_t get_evaluate_count() const { return evaluate_count; }
	int64_t get_evaluate_usec() const { return evaluate_usec; }
	int64_t get_enqueue_count() const { return enqueue_count; }
	int64_t get_enqueue_usec() const { return enqueue_usec; }
	int64_t get_flush_count() const { return flush_count; }
	int64_t get_flush_usec() const { return flush_usec; }
	int64_t get_error_count() const { return error_count; }
	int64_t get_warning_count() const { return warning_count; }
	int64_t get_max_queue_depth() const { return max_queue_depth; }
	int64_t get_symbol_count() const { return symbol_count; }
	int64_t get_ast_cache_size() const { return ast_cache_size; }
	int64_t get_file_cache_size() const { return file_cache_size; }

protected:
	static void _bind_methods();

private:
	int64_t ast_cache_hits = 0;
	int64_t ast_cache_misses = 0;
	int64_t file_cache_hits = 0;
	int64_t file_cache_misses = 0;
	int64_t parse_count = 0;
	int64_t parse_usec = 0;
	int64_t evaluate_count = 0;
	int64_t evaluate_usec = 0;
	int64_t enqueue_count = 0;
	int64_t enqueue_usec = 0;
	int64_t flush_count = 0;
	int64_t flush_usec = 0;
	int64_t error_count = 0;
	int64_t warning_count = 0;
	int64_t max_queue_depth = 0;
	int64_t symbol_count = 0;
	int64_t ast_cache_size = 0;
	int64_t file_cache_size = 0;
};

} // namespace godot
