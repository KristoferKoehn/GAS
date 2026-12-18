#include "core/engine.h"

#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include <algorithm>
#include <limits>
#include <set>

namespace gas {

namespace {

bool is_horizontal_space(char32_t c) {
	return c == U' ' || c == U'\t';
}

bool is_digit(char32_t c) {
	return c >= U'0' && c <= U'9';
}

// Returns true if the line (ignoring a trailing CR) starts with optional
// horizontal whitespace followed by [digits]. `prefix_end` is the index just
// after the closing bracket and is used to mask the marker while preserving
// column positions for the rest of the line.
bool parse_marker(const String &line, int64_t content_length, int64_t &priority, int64_t &prefix_end) {
	int64_t i = 0;
	while (i < content_length && is_horizontal_space(line.unicode_at(i))) {
		i += 1;
	}
	if (i >= content_length || line.unicode_at(i) != U'[') {
		return false;
	}
	i += 1;
	const int64_t digit_start = i;
	while (i < content_length && is_digit(line.unicode_at(i))) {
		i += 1;
	}
	if (i == digit_start || i >= content_length || line.unicode_at(i) != U']') {
		return false;
	}

	int64_t value = 0;
	bool overflow = false;
	for (int64_t j = digit_start; j < i; ++j) {
		const int digit = static_cast<int>(line.unicode_at(j) - U'0');
		if (value > (std::numeric_limits<int64_t>::max() - digit) / 10) {
			overflow = true;
			break;
		}
		value = value * 10 + digit;
	}
	priority = overflow ? std::numeric_limits<int64_t>::max() : value;
	prefix_end = i + 1;
	return true;
}

bool object_has_property(Object *object, const StringName &property_name) {
	const TypedArray<Dictionary> properties = object->get_property_list();
	for (int64_t i = 0; i < properties.size(); ++i) {
		const Dictionary property = properties[i];
		const Variant name_value = property.get("name", Variant());
		if (name_value.get_type() == Variant::STRING || name_value.get_type() == Variant::STRING_NAME) {
			if (String(name_value) == String(property_name)) {
				return true;
			}
		}
	}
	return false;
}

} // namespace

int64_t saturating_add(int64_t left, int64_t right) {
	if (right > 0 && left > std::numeric_limits<int64_t>::max() - right) {
		return std::numeric_limits<int64_t>::max();
	}
	if (right < 0 && left < std::numeric_limits<int64_t>::min() - right) {
		return std::numeric_limits<int64_t>::min();
	}
	return left + right;
}

std::vector<BlockSource> split_blocks(const String &source) {
	std::vector<BlockSource> result;
	if (source.is_empty()) {
		return result;
	}

	const PackedStringArray lines = source.split("\n", true);
	BlockSource current;
	bool has_current = false;

	const int64_t line_count = lines.size();
	for (int64_t line_index = 0; line_index < line_count; ++line_index) {
		const String line = lines[line_index];
		const bool has_newline = line_index < line_count - 1;
		int64_t content_length = line.length();
		if (content_length > 0 && line.unicode_at(content_length - 1) == U'\r') {
			content_length -= 1;
		}

		int64_t priority = 0;
		int64_t prefix_end = 0;
		if (parse_marker(line, content_length, priority, prefix_end)) {
			if (has_current) {
				result.push_back(current);
			}
			current = BlockSource();
			current.priority = priority;
			String masked;
			for (int64_t i = 0; i < prefix_end; ++i) {
				masked += " ";
			}
			masked += line.substr(prefix_end);
			current.source = masked;
			if (has_newline) {
				current.source += "\n";
			}
			has_current = true;
			continue;
		}

		if (!has_current) {
			current = BlockSource();
			has_current = true;
		}
		current.source += line;
		if (has_newline) {
			current.source += "\n";
		}
	}

	if (has_current) {
		result.push_back(current);
	}
	return result;
}

// ---------------------------------------------------------------------------
// AstCache
// ---------------------------------------------------------------------------

bool AstCache::get(const String &source, ProgramPtr &out) {
	if (limit <= 0) {
		return false;
	}
	const std::string key = string_to_utf8(source);
	const auto it = lookup.find(key);
	if (it == lookup.end()) {
		return false;
	}
	entries.splice(entries.begin(), entries, it->second);
	out = it->second->program;
	return true;
}

void AstCache::store(const String &source, const ProgramPtr &program) {
	if (limit <= 0 || !program) {
		return;
	}
	const std::string key = string_to_utf8(source);
	const auto it = lookup.find(key);
	if (it != lookup.end()) {
		entries.erase(it->second);
		lookup.erase(it);
	}
	entries.push_front(Entry{ key, program });
	lookup[key] = entries.begin();
	while (static_cast<int>(entries.size()) > limit) {
		const auto last = std::prev(entries.end());
		lookup.erase(last->key);
		entries.pop_back();
	}
}

void AstCache::clear() {
	entries.clear();
	lookup.clear();
}

// ---------------------------------------------------------------------------
// FileCache
// ---------------------------------------------------------------------------

ScriptPtr FileCache::fetch(const String &path, uint64_t content_hash) {
	if (limit <= 0) {
		return ScriptPtr();
	}
	const std::string key = string_to_utf8(path);
	const auto it = lookup.find(key);
	if (it == lookup.end()) {
		return ScriptPtr();
	}
	if (it->second->content_hash != content_hash) {
		entries.erase(it->second);
		lookup.erase(it);
		return ScriptPtr();
	}
	entries.splice(entries.begin(), entries, it->second);
	return it->second->script;
}

void FileCache::store(const String &path, uint64_t content_hash, const ScriptPtr &script) {
	if (limit <= 0 || !script) {
		return;
	}
	const std::string key = string_to_utf8(path);
	const auto it = lookup.find(key);
	if (it != lookup.end()) {
		entries.erase(it->second);
		lookup.erase(it);
	}
	entries.push_front(Entry{ key, content_hash, script });
	lookup[key] = entries.begin();
	while (static_cast<int>(entries.size()) > limit) {
		const auto last = std::prev(entries.end());
		lookup.erase(last->key);
		entries.pop_back();
	}
}

void FileCache::invalidate(const String &path) {
	const auto it = lookup.find(string_to_utf8(path));
	if (it != lookup.end()) {
		entries.erase(it->second);
		lookup.erase(it);
	}
}

void FileCache::clear() {
	entries.clear();
	lookup.clear();
}

// ---------------------------------------------------------------------------
// PriorityQueue
// ---------------------------------------------------------------------------

void PriorityQueue::push(QueuedExpression item) {
	size_t index = items.size();
	for (size_t i = 0; i < items.size(); ++i) {
		if (item.priority < items[i].priority) {
			index = i;
			break;
		}
	}
	items.insert(items.begin() + static_cast<std::ptrdiff_t>(index), std::move(item));
}

QueuedExpression PriorityQueue::pop() {
	if (items.empty()) {
		return QueuedExpression();
	}
	QueuedExpression item = std::move(items.front());
	items.erase(items.begin());
	return item;
}

// ---------------------------------------------------------------------------
// Pipeline
// ---------------------------------------------------------------------------

ParseOutput Pipeline::parse(const String &source, const String &file) {
	ProfilerState *prof = config.profiler.get();
	const int64_t started = prof ? now_usec() : 0;
	ParseOutput output;

	ProgramPtr cached;
	if (ast_cache.get(source, cached)) {
		if (prof) {
			prof->ast_cache_hits += 1;
			prof->parse_count += 1;
			prof->parse_usec += now_usec() - started;
		}
		output.program = cached;
		return output;
	}

	if (prof) {
		prof->ast_cache_misses += 1;
	}

	output = parse_source(source, config.max_expression_depth, file);
	if (prof) {
		prof->parse_count += 1;
		prof->parse_usec += now_usec() - started;
	}
	if (output.errors.empty() && output.program) {
		ast_cache.store(source, output.program);
	}
	return output;
}

EvalOutcome Pipeline::evaluate(const ProgramPtr &program, const String &source, const String &file) {
	ProfilerState *prof = config.profiler.get();
	const int64_t started = prof ? now_usec() : 0;
	Evaluator evaluator(config, registry, environment, source, file);
	EvalOutcome outcome = evaluator.evaluate(program);
	if (prof) {
		prof->evaluate_count += 1;
		prof->evaluate_usec += now_usec() - started;
	}
	return outcome;
}

// ---------------------------------------------------------------------------
// ScriptLoader
// ---------------------------------------------------------------------------

LoadOutcome ScriptLoader::load(const String &path) {
	LoadOutcome outcome;
	ProfilerState *prof = config.profiler.get();

	Ref<FileAccess> file = FileAccess::open(path, FileAccess::READ);
	if (file.is_null()) {
		add_error(outcome.errors, ErrorCode::IO, "Could not open file: " + path, 0, 0, String(), path);
		return outcome;
	}
	const String content = file->get_as_text();
	const uint64_t content_hash = hash_string(content);

	ScriptPtr cached = file_cache.fetch(path, content_hash);
	if (cached) {
		if (prof) {
			prof->file_cache_hits += 1;
		}
		outcome.script = cached;
		return outcome;
	}
	if (prof) {
		prof->file_cache_misses += 1;
	}

	ScriptPtr script = std::make_shared<LoadedScript>();
	script->path = path;
	script->content_hash = content_hash;

	const std::vector<BlockSource> blocks = split_blocks(content);
	for (const BlockSource &block : blocks) {
		ParseOutput parsed = pipeline.parse(block.source, path);
		if (!parsed.errors.empty()) {
			for (const Error &error : parsed.errors) {
				outcome.errors.push_back(error);
			}
			continue;
		}
		if (!parsed.program || parsed.program->statements.empty()) {
			continue; // Ignore blank and comment-only blocks.
		}
		script->blocks.push_back(block);
		script->programs.push_back(parsed.program);
	}

	if (!outcome.errors.empty()) {
		return outcome;
	}

	file_cache.store(path, content_hash, script);
	outcome.script = script;
	return outcome;
}

// ---------------------------------------------------------------------------
// LibraryLoader
// ---------------------------------------------------------------------------

void LibraryLoader::clear() {
	registry.clear_library();
	instances.clear();
	origins.clear();
}

ResultData LibraryLoader::reload() {
	clear();
	ResultData result;
	if (!is_library_mode(config.function_mode)) {
		return result;
	}
	if (config.library_paths.empty()) {
		return result;
	}

	for (const String &path : config.library_paths) {
		scan_dir(path, result.errors, result.warnings);
	}
	result.ok = result.errors.empty();
	return result;
}

void LibraryLoader::scan_dir(const String &dir_path, std::vector<Error> &errors, std::vector<Error> &warnings) {
	Ref<DirAccess> dir = DirAccess::open(dir_path);
	if (dir.is_null()) {
		add_error(errors, ErrorCode::IO, "Could not open function folder: " + dir_path, 0, 0, String(), dir_path);
		return;
	}

	struct Entry {
		String name;
		bool is_directory = false;
	};
	std::vector<Entry> entries;

	if (dir->list_dir_begin() != OK) {
		add_error(errors, ErrorCode::IO, "Could not list function folder: " + dir_path, 0, 0, String(), dir_path);
		return;
	}
	String name = dir->get_next();
	while (!name.is_empty()) {
		if (name != "." && name != ".." && !name.begins_with(".")) {
			entries.push_back(Entry{ name, dir->current_is_dir() });
		}
		name = dir->get_next();
	}
	dir->list_dir_end();

	std::sort(entries.begin(), entries.end(), [](const Entry &a, const Entry &b) {
		if (a.is_directory != b.is_directory) {
			return a.is_directory; // Depth-first, directories first, deterministically.
		}
		return a.name < b.name;
	});

	std::set<std::string> loaded_files;
	for (const Entry &entry : entries) {
		const String child_path = dir_path.path_join(entry.name);
		if (entry.is_directory) {
			if (config.library_search_recursive) {
				scan_dir(child_path, errors, warnings);
			}
			continue;
		}

		// Exported projects may expose remapped scripts as "foo.gd.remap"
		// instead of "foo.gd"; load through the canonical .gd path. Deduplicate
		// in case both entries are visible in an editor build.
		String library_path;
		if (entry.name.ends_with(".gd.remap")) {
			library_path = dir_path.path_join(entry.name.substr(0, entry.name.length() - 6));
		} else if (entry.name.ends_with(".gd")) {
			library_path = child_path;
		} else {
			continue;
		}
		if (loaded_files.insert(string_to_utf8(library_path)).second) {
			load_library_file(library_path, errors, warnings);
		}
	}
}

void LibraryLoader::load_library_file(const String &path, std::vector<Error> &errors, std::vector<Error> &warnings) {
	Ref<Resource> resource = ResourceLoader::get_singleton()->load(path, "Script", ResourceLoader::CACHE_MODE_IGNORE);
	Ref<GDScript> script = resource;
	if (script.is_null() || !script->can_instantiate()) {
		add_error(errors, ErrorCode::IO, "Could not load function library: " + path, 0, 0, String(), path);
		return;
	}

	Variant created = script->new_();
	Ref<RefCounted> instance = created;
	if (instance.is_null()) {
		add_error(errors, ErrorCode::INVALID_ARGUMENT, "Function library must extend RefCounted: " + path, 0, 0, String(), path);
		return;
	}
	instances.push_back(instance);

	if (object_has_property(instance.ptr(), "rng") && config.rng.is_valid()) {
		instance->set("rng", config.rng);
	}

	const Variant metadata_value = instance->get("metadata");
	if (metadata_value.get_type() != Variant::DICTIONARY) {
		add_error(errors, ErrorCode::INVALID_ARGUMENT, "Function library has no metadata Dictionary: " + path, 0, 0, String(), path);
		return;
	}

	const Dictionary metadata = metadata_value;
	const Array keys = metadata.keys();
	for (int64_t i = 0; i < keys.size(); ++i) {
		const Variant key_value = keys[i];
		if (key_value.get_type() != Variant::STRING) {
			add_error(errors, ErrorCode::INVALID_ARGUMENT, "metadata key is not a String in " + path, 0, 0, String(), path);
			continue;
		}
		const String function_name = key_value;
		const Variant callable_value = metadata[key_value];
		if (callable_value.get_type() != Variant::CALLABLE) {
			add_error(errors, ErrorCode::INVALID_ARGUMENT, "metadata entry '" + function_name + "' is not a Callable in " + path, 0, 0, String(), path);
			continue;
		}
		const Callable callable = callable_value;
		if (!callable.is_valid()) {
			add_error(errors, ErrorCode::INVALID_ARGUMENT, "metadata entry '" + function_name + "' is not a valid Callable in " + path, 0, 0, String(), path);
			continue;
		}

		const std::string key = string_to_utf8(function_name);
		const auto origin_it = origins.find(key);
		const LibraryAddResult added = registry.add_library_entry(function_name, callable, config.library_conflict);
		switch (added) {
			case LibraryAddResult::ADDED:
				origins[key] = path;
				break;
			case LibraryAddResult::BLOCKED_BY_EXPLICIT:
				if (config.library_conflict == CONFLICT_REPORT) {
					add_error(warnings, ErrorCode::INVALID_ARGUMENT,
							"Function '" + function_name + "' from " + path + " conflicts with an explicit registration; keeping the explicit registration.",
							0, 0, String(), path);
				}
				break;
			case LibraryAddResult::DUPLICATE_LIBRARY: {
				String prior = origin_it != origins.end() ? origin_it->second : String("an earlier library");
				add_error(warnings, ErrorCode::INVALID_ARGUMENT,
						"Function '" + function_name + "' from " + path + " conflicts with " + prior + "; keeping the first library entry.",
						0, 0, String(), path);
				break;
			}
		}
	}
}

// ---------------------------------------------------------------------------
// Engine
// ---------------------------------------------------------------------------

Engine::Engine(Config p_config) :
		config(std::move(p_config)),
		environment(),
		registry(),
		ast_cache(config.ast_cache_limit),
		file_cache(config.file_cache_limit),
		pipeline(config, registry, environment, ast_cache),
		script_loader(config, pipeline, file_cache),
		queue(),
		library_loader(config, registry) {
	if (config.rng.is_null()) {
		config.rng.instantiate();
	}
	if (config.auto_load_libraries && is_library_mode(config.function_mode)) {
		init_result = library_loader.reload();
	} else {
		init_result = ResultData();
	}
}

void Engine::add_pending_errors(const std::vector<Error> &errors) {
	for (const Error &error : errors) {
		pending_errors.push_back(error);
	}
}

void Engine::add_pending_warnings(const std::vector<Error> &warnings) {
	for (const Error &warning : warnings) {
		pending_warnings.push_back(warning);
	}
}

bool Engine::queue_program(const ProgramPtr &program, const String &source, const String &file, int64_t priority) {
	if (!program) {
		return false;
	}
	QueuedExpression queued;
	queued.priority = priority;
	queued.program = program;
	queued.source = source;
	queued.file = file;
	queue.push(std::move(queued));
	return true;
}

void Engine::benchmark_enqueue(int64_t count, int64_t started_usec) {
	ProfilerState *prof = profiler();
	if (!prof) {
		return;
	}
	prof->enqueue_count += count;
	prof->enqueue_usec += now_usec() - started_usec;
	prof->max_queue_depth = std::max(prof->max_queue_depth, queue.size());
}

bool Engine::enqueue(const String &source, int64_t priority) {
	ProfilerState *prof = profiler();
	const int64_t started = prof ? now_usec() : 0;

	ParseOutput parsed = pipeline.parse(source, String());
	if (!parsed.errors.empty() || !parsed.program) {
		add_pending_errors(parsed.errors);
		return false;
	}
	if (parsed.program->statements.empty()) {
		add_error(pending_errors, ErrorCode::PARSE, "Expression is empty.", 1, 1, source, String());
		return false;
	}
	if (!queue_program(parsed.program, source, String(), priority)) {
		return false;
	}
	benchmark_enqueue(1, started);
	return true;
}

bool Engine::enqueue_blocks(const String &source, int64_t base_priority) {
	ProfilerState *prof = profiler();
	const int64_t started = prof ? now_usec() : 0;

	const std::vector<BlockSource> blocks = split_blocks(source);
	struct PendingBlock {
		ProgramPtr program;
		String source;
		int64_t priority = 0;
	};
	std::vector<PendingBlock> pending;
	std::vector<Error> errors;

	for (const BlockSource &block : blocks) {
		ParseOutput parsed = pipeline.parse(block.source, String());
		if (!parsed.errors.empty()) {
			for (const Error &error : parsed.errors) {
				errors.push_back(error);
			}
			continue;
		}
		if (!parsed.program || parsed.program->statements.empty()) {
			continue; // Ignore blank and comment-only blocks.
		}
		pending.push_back(PendingBlock{ parsed.program, block.source, saturating_add(block.priority, base_priority) });
	}

	if (!errors.empty()) {
		add_pending_errors(errors);
		return false;
	}

	for (const PendingBlock &block : pending) {
		queue_program(block.program, block.source, String(), block.priority);
	}
	if (!pending.empty()) {
		benchmark_enqueue(static_cast<int64_t>(pending.size()), started);
	}
	return true;
}

bool Engine::enqueue_file(const String &path, int64_t base_priority) {
	ProfilerState *prof = profiler();
	const int64_t started = prof ? now_usec() : 0;

	LoadOutcome loaded = script_loader.load(path);
	if (!loaded.script) {
		add_pending_errors(loaded.errors);
		return false;
	}

	const ScriptPtr &script = loaded.script;
	const size_t count = std::min(script->blocks.size(), script->programs.size());
	for (size_t i = 0; i < count; ++i) {
		queue_program(script->programs[i], script->blocks[i].source, path, saturating_add(script->blocks[i].priority, base_priority));
	}
	if (count > 0) {
		benchmark_enqueue(static_cast<int64_t>(count), started);
	}
	return true;
}

ResultData Engine::flush() {
	ProfilerState *prof = profiler();
	const int64_t started = prof ? now_usec() : 0;

	ResultData result;
	result.errors = std::move(pending_errors);
	pending_errors.clear();
	result.warnings = std::move(pending_warnings);
	pending_warnings.clear();

	bool had_error = !result.errors.empty();
	Variant last_value;

	while (!queue.empty()) {
		QueuedExpression item = queue.pop();
		EvalOutcome evaluated = pipeline.evaluate(item.program, item.source, item.file);
		if (evaluated.ok) {
			last_value = evaluated.value;
		} else {
			had_error = true;
			for (const Error &error : evaluated.errors) {
				result.errors.push_back(error);
			}
		}
	}

	result.ok = !had_error;
	result.value = result.ok ? last_value : Variant();
	result.symbols = environment.snapshot();

	if (prof) {
		prof->flush_count += 1;
		prof->flush_usec += now_usec() - started;
		prof->error_count += static_cast<int64_t>(result.errors.size());
		prof->warning_count += static_cast<int64_t>(result.warnings.size());
		prof->symbol_count = environment.size();
		prof->ast_cache_size = ast_cache.size();
		prof->file_cache_size = file_cache.size();
	}
	return result;
}

ResultData Engine::reload_libraries() {
	return library_loader.reload();
}

void Engine::set_variable(const String &name, const Variant &value) {
	environment.set(name, value);
}

Variant Engine::get_variable(const String &name) const {
	if (environment.has(name)) {
		return environment.get(name);
	}
	if (config.missing_symbol_is_error) {
		return Variant();
	}
	return config.default_missing_symbol;
}

bool Engine::has_variable(const String &name) const {
	return environment.has(name);
}

void Engine::clear_variables() {
	environment.clear();
}

void Engine::clear_queue() {
	queue.clear();
	pending_errors.clear();
	pending_warnings.clear();
}

void Engine::clear_functions() {
	registry.clear_explicit();
}

void Engine::clear_cache() {
	ast_cache.clear();
	file_cache.clear();
}

void Engine::register_function(const String &name, const Callable &callable) {
	if (!name.is_empty() && callable.is_valid()) {
		registry.register_explicit(name, callable);
	}
}

void Engine::register_functions(const Dictionary &entries) {
	const Array keys = entries.keys();
	for (int64_t i = 0; i < keys.size(); ++i) {
		const Variant key = keys[i];
		const Variant value = entries[key];
		if (key.get_type() != Variant::STRING || value.get_type() != Variant::CALLABLE) {
			continue;
		}
		const Callable callable = value;
		if (callable.is_valid()) {
			registry.register_explicit(key, callable);
		}
	}
}

bool Engine::has_function(const String &name) const {
	return registry.resolve(name, config.function_mode).is_valid();
}

int64_t Engine::symbol_count() const {
	return environment.size();
}

} // namespace gas
