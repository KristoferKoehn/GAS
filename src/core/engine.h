#pragma once

#include "core/ast.h"
#include "core/evaluator.h"
#include "core/lexer.h"
#include "core/parser.h"
#include "core/runtime.h"
#include "core/types.h"

#include <godot_cpp/classes/gd_script.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>

#include <cstdint>
#include <list>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace gas {

struct BlockSource {
	int64_t priority = 0;
	String source;
};

// Split .gas source into priority blocks. A marker is a line that starts
// (after optional horizontal whitespace) with [digits]. Content before the
// first marker becomes a priority-0 prelude block instead of being dropped.
std::vector<BlockSource> split_blocks(const String &source);

// ---------------------------------------------------------------------------
// Caches
// ---------------------------------------------------------------------------

class AstCache {
public:
	explicit AstCache(int limit) :
			limit(limit < 0 ? 0 : limit) {}

	bool get(const String &source, ProgramPtr &out);
	void store(const String &source, const ProgramPtr &program);
	void clear();
	int64_t size() const { return static_cast<int64_t>(entries.size()); }

private:
	struct Entry {
		std::string key;
		ProgramPtr program;
	};
	int limit = 0;
	std::list<Entry> entries;
	std::unordered_map<std::string, std::list<Entry>::iterator> lookup;
};

struct LoadedScript;
using ScriptPtr = std::shared_ptr<LoadedScript>;

class FileCache {
public:
	explicit FileCache(int limit) :
			limit(limit < 0 ? 0 : limit) {}

	ScriptPtr fetch(const String &path, uint64_t content_hash);
	void store(const String &path, uint64_t content_hash, const ScriptPtr &script);
	void invalidate(const String &path);
	void clear();
	int64_t size() const { return static_cast<int64_t>(entries.size()); }

private:
	struct Entry {
		std::string key;
		uint64_t content_hash = 0;
		ScriptPtr script;
	};
	int limit = 0;
	std::list<Entry> entries;
	std::unordered_map<std::string, std::list<Entry>::iterator> lookup;
};

// ---------------------------------------------------------------------------
// Priority queue
// ---------------------------------------------------------------------------

struct QueuedExpression {
	int64_t priority = 0;
	ProgramPtr program;
	String source;
	String file;
};

class PriorityQueue {
public:
	void push(QueuedExpression item);
	QueuedExpression pop();
	bool empty() const { return items.empty(); }
	void clear() { items.clear(); }
	int64_t size() const { return static_cast<int64_t>(items.size()); }

private:
	std::vector<QueuedExpression> items;
};

// ---------------------------------------------------------------------------
// Pipeline, file loader and function library loader
// ---------------------------------------------------------------------------

class Pipeline {
public:
	Pipeline(const Config &p_config, const FunctionRegistry &p_registry, Environment &p_environment, AstCache &p_ast_cache) :
			config(p_config), registry(p_registry), environment(p_environment), ast_cache(p_ast_cache) {}

	ParseOutput parse(const String &source, const String &file);
	EvalOutcome evaluate(const ProgramPtr &program, const String &source, const String &file);

private:
	const Config &config;
	const FunctionRegistry &registry;
	Environment &environment;
	AstCache &ast_cache;
};

struct LoadedScript {
	String path;
	uint64_t content_hash = 0;
	std::vector<BlockSource> blocks;
	std::vector<ProgramPtr> programs;
};

struct LoadOutcome {
	ScriptPtr script;
	std::vector<Error> errors;
};

class ScriptLoader {
public:
	ScriptLoader(const Config &p_config, Pipeline &p_pipeline, FileCache &p_file_cache) :
			config(p_config), pipeline(p_pipeline), file_cache(p_file_cache) {}

	LoadOutcome load(const String &path);

private:
	const Config &config;
	Pipeline &pipeline;
	FileCache &file_cache;
};

class LibraryLoader {
public:
	LibraryLoader(const Config &p_config, FunctionRegistry &p_registry) :
			config(p_config), registry(p_registry) {}

	ResultData reload();
	void clear();

private:
	const Config &config;
	FunctionRegistry &registry;
	std::vector<Ref<RefCounted>> instances;
	std::map<std::string, String> origins;

	void scan_dir(const String &dir_path, std::vector<Error> &errors, std::vector<Error> &warnings);
	void load_library_file(const String &path, std::vector<Error> &errors, std::vector<Error> &warnings);
};

// ---------------------------------------------------------------------------
// Interpreter core
// ---------------------------------------------------------------------------

class Engine {
public:
	explicit Engine(Config config);

	bool enqueue(const String &source, int64_t priority);
	bool enqueue_blocks(const String &source, int64_t base_priority);
	bool enqueue_file(const String &path, int64_t base_priority);

	ResultData flush();
	ResultData reload_libraries();

	void set_variable(const String &name, const Variant &value);
	Variant get_variable(const String &name) const;
	bool has_variable(const String &name) const;
	void clear_variables();
	void clear_queue();
	void clear_functions();
	void clear_cache();

	void register_function(const String &name, const Callable &callable);
	void register_functions(const Dictionary &entries);
	bool has_function(const String &name) const;
	int64_t symbol_count() const;
	const Config &get_config() const { return config; }
	const ResultData &get_init_result() const { return init_result; }

private:
	Config config;
	Environment environment;
	FunctionRegistry registry;
	AstCache ast_cache;
	FileCache file_cache;
	Pipeline pipeline;
	ScriptLoader script_loader;
	PriorityQueue queue;
	LibraryLoader library_loader;
	std::vector<Error> pending_errors;
	std::vector<Error> pending_warnings;
	ResultData init_result;

	ProfilerState *profiler() const { return config.profiler.get(); }
	void add_pending_errors(const std::vector<Error> &errors);
	void add_pending_warnings(const std::vector<Error> &warnings);
	bool queue_program(const ProgramPtr &program, const String &source, const String &file, int64_t priority);
	void benchmark_enqueue(int64_t count, int64_t started_usec);
};

int64_t saturating_add(int64_t left, int64_t right);

} // namespace gas
