extends RefCounted

const H = preload("res://tests/test_helpers.gd")
const SUITE_NAME := "files-and-libraries"
const LIB_TEMPLATE := "extends RefCounted\n\nvar metadata: Dictionary[String, Callable] = {\n    \"%s\": _value,\n}\n\nfunc _value() -> int:\n    return %d\n"


func run(t) -> void:
	_block_splitting(t)
	_example_scripts(t)
	_file_loading(t)
	_file_cache_invalidation(t)
	_library_scanning(t)
	_library_duplicate_and_reload(t)
	_library_conflict_modes(t)
	_library_failures(t)


func _block_splitting(t) -> void:
	t.test("prelude, markers, comments, and strings")
	var interpreter: GASInterpreter = H.bare_interpreter()
	var source: String = "$trace = \"prelude\"\n[10]\n$text = \"[20]\"\n$trace = $trace + \"|ten\"\n# [5] comment with a marker inside\n$trace = $trace + \"|stillTen\"\n[20] $trace = $trace + \"|twenty\""
	var queued: bool = interpreter.enqueue_blocks(source)
	var result: GASResult = interpreter.flush()
	t.ok(queued)
	t.ok(result.ok, result.first_error().to_string() if not result.ok else "")
	t.eq(result.symbol_table.get("text", null), "[20]")
	t.eq(result.symbol_table.get("trace", null), "prelude|ten|stillTen|twenty")

	t.test("same-line block content and base priorities")
	var inline: GASInterpreter = H.bare_interpreter()
	inline.set_variable("trace", "")
	t.ok(inline.enqueue_blocks("[20]\n$trace = $trace + \"B\"\n[10] $trace = $trace + \"A\""))
	var inline_result: GASResult = inline.flush()
	t.ok(inline_result.ok)
	t.eq(inline_result.symbol_table.get("trace", null), "AB")

	var base: GASInterpreter = H.bare_interpreter()
	base.set_variable("trace", "")
	t.ok(base.enqueue_blocks("[10]\n$trace = $trace + \"ten\"\n[20]\n$trace = $trace + \"twenty\"", 5))
	t.ok(base.enqueue("$trace = $trace + \"inline\"", 17))
	var base_result: GASResult = base.flush()
	t.ok(base_result.ok)
	t.eq(base_result.symbol_table.get("trace", null), "teninlinetwenty")

	t.test("markers may be indented")
	var indented: GASInterpreter = H.bare_interpreter()
	t.ok(indented.enqueue_blocks("   [10] $value = 4\n"))
	var indented_result: GASResult = indented.flush()
	t.ok(indented_result.ok)
	t.eq(indented_result.symbol_table.get("value", null), 4.0)


func _example_scripts(t) -> void:
	t.test("all bundled example scripts load and run")
	var names: Array[String] = []
	var dir: DirAccess = DirAccess.open("res://addons/gas/gas_scripts")
	t.ok(dir != null)
	if dir == null:
		return
	dir.list_dir_begin()
	var name: String = dir.get_next()
	while name != "":
		if not dir.current_is_dir() and name.ends_with(".gas"):
			names.append(name)
		name = dir.get_next()
	dir.list_dir_end()
	names.sort()
	t.ok(names.size() >= 30)
	var interpreter: GASInterpreter = H.library_interpreter(99)
	var seeded_variables: Array[String] = ["level", "a", "strength", "resistance", "fire", "ice", "physical", "hp", "max_hp", "healing", "crit_chance", "crit_multiplier", "armor", "dodge", "mana", "max_mana", "poison", "burn", "wisdom", "intelligence", "fire_resistance", "hit_roll", "crit"]
	for file_name: String in names:
		interpreter.clear_queue()
		interpreter.clear_variables()
		for variable: String in seeded_variables:
			interpreter.set_variable(variable, 5.0)
		var queued: bool = interpreter.enqueue_file("res://addons/gas/gas_scripts".path_join(file_name))
		var result: GASResult = interpreter.flush()
		t.ok(queued, file_name + ": " + (result.first_error().to_string() if result.first_error() != null else "not queued"))
		t.ok(result.ok, file_name + ": " + (result.first_error().to_string() if result.first_error() != null else "ok"))


func _file_loading(t) -> void:
	t.test("file blocks, prefixes, and trailing comment blocks")
	var dir: String = H.temp_dir("files")
	var path: String = dir.path_join("prelude.gas")
	H.write_text(path, "$lead = \"prelude\"\n[10]\n$trace = $lead + \"|ten\"\n# [99] comment marker\n[20]\n$trace = $trace + \"|twenty\"\n[30]\n# trailing empty block\n")
	var interpreter: GASInterpreter = H.bare_interpreter()
	var queued: bool = interpreter.enqueue_file(path)
	var result: GASResult = interpreter.flush()
	t.ok(queued)
	t.ok(result.ok, result.first_error().to_string() if not result.ok else "")
	t.eq(result.symbol_table.get("lead", null), "prelude")
	t.eq(result.symbol_table.get("trace", null), "prelude|ten|twenty")

	t.test("file base priority")
	var base_path: String = dir.path_join("base.gas")
	H.write_text(base_path, "[10]\n$trace = $trace + \"ten\"\n[20]\n$trace = $trace + \"twenty\"\n")
	var base_interpreter: GASInterpreter = H.bare_interpreter()
	base_interpreter.set_variable("trace", "")
	t.ok(base_interpreter.enqueue("$trace = $trace + \"inline\"", 17))
	t.ok(base_interpreter.enqueue_file(base_path, 5))
	var base_result: GASResult = base_interpreter.flush()
	t.ok(base_result.ok, base_result.first_error().to_string() if not base_result.ok else "")
	t.eq(base_result.symbol_table.get("trace", null), "teninlinetwenty")

	t.test("malformed file is atomic and carries file context")
	var bad_path: String = dir.path_join("bad.gas")
	H.write_text(bad_path, "[10]\n$good = 1\n[20]\n$bad = (1 + 2\n")
	var bad_interpreter: GASInterpreter = H.bare_interpreter()
	var bad_queued: bool = bad_interpreter.enqueue_file(bad_path)
	var bad_result: GASResult = bad_interpreter.flush()
	t.ok(not bad_queued)
	t.ok(not bad_result.ok)
	t.ok(bad_result.errors.size() >= 1)
	if bad_result.first_error() != null:
		t.eq(bad_result.first_error().file, bad_path)
		t.eq(bad_result.first_error().code, GASError.Code.PARSE)
		t.ok(bad_result.first_error().line > 0 and bad_result.first_error().column > 0)
		t.ok(not bad_result.first_error().source.is_empty())
	t.eq(bad_interpreter.has_variable("good"), false)

	t.test("missing and empty files")
	var missing_interpreter: GASInterpreter = H.bare_interpreter()
	var missing_path: String = dir.path_join("does_not_exist.gas")
	t.ok(not missing_interpreter.enqueue_file(missing_path))
	var missing_result: GASResult = missing_interpreter.flush()
	t.ok(not missing_result.ok)
	if missing_result.first_error() != null:
		t.eq(missing_result.first_error().code, GASError.Code.IO)
		t.eq(missing_result.first_error().file, missing_path)

	var empty_path: String = dir.path_join("empty.gas")
	H.write_text(empty_path, "")
	var empty_interpreter: GASInterpreter = H.bare_interpreter()
	t.ok(empty_interpreter.enqueue_file(empty_path))
	var empty_result: GASResult = empty_interpreter.flush()
	t.ok(empty_result.ok)
	t.eq(empty_result.value, null)

	H.remove_tree(dir)


func _file_cache_invalidation(t) -> void:
	t.test("file cache hits and content-hash invalidation")
	var dir: String = H.temp_dir("file_cache")
	var path: String = dir.path_join("value.gas")
	H.write_text(path, "[10]\n$value = 1\n")

	var config: GASInterpreterConfig = H.bare_config()
	var profiler: GASProfiler = GASProfiler.new()
	config.profiler = profiler
	var interpreter: GASInterpreter = GASInterpreter.create(config)

	t.ok(interpreter.enqueue_file(path))
	var first: GASResult = interpreter.flush()
	t.eq(first.symbol_table.get("value", null), 1.0)
	t.eq(profiler.file_cache_misses, 1)
	t.eq(profiler.file_cache_hits, 0)

	interpreter.clear_queue()
	t.ok(interpreter.enqueue_file(path))
	var second: GASResult = interpreter.flush()
	t.eq(second.symbol_table.get("value", null), 1.0)
	t.eq(profiler.file_cache_misses, 1)
	t.eq(profiler.file_cache_hits, 1)

	# Rewrite immediately. mtime is only second-granular on many filesystems,
	# so this exercises content-based invalidation, not timestamp changes.
	H.write_text(path, "[10]\n$value = 2\n")
	interpreter.clear_queue()
	t.ok(interpreter.enqueue_file(path))
	var third: GASResult = interpreter.flush()
	t.eq(third.symbol_table.get("value", null), 2.0)
	t.ok(profiler.file_cache_misses >= 2)

	interpreter.clear_cache()
	interpreter.clear_queue()
	t.ok(interpreter.enqueue_file(path))
	var after_clear: GASResult = interpreter.flush()
	t.eq(after_clear.symbol_table.get("value", null), 2.0)
	t.ok(profiler.file_cache_misses >= 3)

	H.remove_tree(dir)


func _library_scanning(t) -> void:
	t.test("recursive scanning and library-only functions")
	var dir: String = H.temp_dir("libs_scan")
	H.write_text(dir.path_join("top_lib.gd"), LIB_TEMPLATE % ["top_value", 1])
	H.write_text(dir.path_join("nested").path_join("deep_lib.gd"), LIB_TEMPLATE % ["deep_value", 2])

	var config: GASInterpreterConfig = H.bare_config()
	config.function_mode = GASInterpreterConfig.FunctionMode.REGISTRY_AND_LIBRARY
	config.auto_load_libraries = true
	config.library_paths = [dir]
	config.library_search_recursive = true
	var interpreter: GASInterpreter = GASInterpreter.create(config)
	t.ok(interpreter.get_init_result().ok, interpreter.get_init_result().first_error().to_string() if not interpreter.get_init_result().ok else "")
	t.ok(interpreter.has_function("top_value"))
	t.ok(interpreter.has_function("deep_value"))
	var result: GASResult = H.evaluate(interpreter, "$x = top_value() + deep_value()")
	t.ok(result.ok)
	t.eq(result.symbol_table.get("x", null), 3.0)

	var no_recursion_config: GASInterpreterConfig = H.bare_config()
	no_recursion_config.function_mode = GASInterpreterConfig.FunctionMode.REGISTRY_AND_LIBRARY
	no_recursion_config.auto_load_libraries = true
	no_recursion_config.library_paths = [dir]
	no_recursion_config.library_search_recursive = false
	var shallow: GASInterpreter = GASInterpreter.create(no_recursion_config)
	t.ok(shallow.has_function("top_value"))
	t.ok(not shallow.has_function("deep_value"))

	H.remove_tree(dir)


func _library_duplicate_and_reload(t) -> void:
	t.test("duplicate library functions are deterministic and warned")
	var dir: String = H.temp_dir("libs_dupe")
	H.write_text(dir.path_join("a_lib.gd"), LIB_TEMPLATE % ["dupe", 1])
	H.write_text(dir.path_join("b_lib.gd"), LIB_TEMPLATE % ["dupe", 2])
	var config: GASInterpreterConfig = H.bare_config()
	config.function_mode = GASInterpreterConfig.FunctionMode.REGISTRY_AND_LIBRARY
	config.auto_load_libraries = true
	config.library_paths = [dir]
	var interpreter: GASInterpreter = GASInterpreter.create(config)
	t.ok(interpreter.get_init_result().ok)
	t.ok(interpreter.get_init_result().warnings.size() >= 1, "duplicate library functions must be reported at initialization")
	var result: GASResult = H.evaluate(interpreter, "$x = dupe()")
	t.ok(result.ok, result.first_error().to_string() if not result.ok else "")
	t.eq(result.symbol_table.get("x", null), 1.0, "first library in sorted order should win")
	var reloaded: GASResult = interpreter.reload_libraries()
	t.ok(reloaded.ok)
	t.ok(reloaded.warnings.size() >= 1)
	H.remove_tree(dir)

	t.test("reload_libraries picks up edited library code")
	var reload_dir: String = H.temp_dir("libs_reload")
	var path: String = reload_dir.path_join("value_lib.gd")
	H.write_text(path, LIB_TEMPLATE % ["lib_value", 1])
	var reload_config: GASInterpreterConfig = H.bare_config()
	reload_config.function_mode = GASInterpreterConfig.FunctionMode.REGISTRY_AND_LIBRARY
	reload_config.auto_load_libraries = true
	reload_config.library_paths = [reload_dir]
	var reload_interp: GASInterpreter = GASInterpreter.create(reload_config)
	var first: GASResult = H.evaluate(reload_interp, "$x = lib_value()")
	t.eq(first.symbol_table.get("x", null), 1.0)
	H.write_text(path, LIB_TEMPLATE % ["lib_value", 9])
	var reload_result: GASResult = reload_interp.reload_libraries()
	t.ok(reload_result.ok, reload_result.first_error().to_string() if not reload_result.ok else "")
	var second: GASResult = H.evaluate(reload_interp, "$x = lib_value()")
	t.ok(second.ok, second.first_error().to_string() if not second.ok else "")
	t.eq(second.symbol_table.get("x", null), 9.0)
	H.remove_tree(reload_dir)


func _library_conflict_modes(t) -> void:
	t.test("REGISTRY_WINS conflict mode")
	var config: GASInterpreterConfig = H.library_config()
	config.library_conflict = GASInterpreterConfig.LibraryConflict.REGISTRY_WINS
	var interpreter: GASInterpreter = GASInterpreter.create(config)
	interpreter.register_function("max", func(_a: Variant, _b: Variant) -> float: return 999.0)
	var reloaded: GASResult = interpreter.reload_libraries()
	t.ok(reloaded.ok)
	t.eq(reloaded.warnings.size(), 0, "REGISTRY_WINS must be quiet")
	var result: GASResult = H.evaluate(interpreter, "$x = max(1, 2)")
	t.eq(result.symbol_table.get("x", null), 999.0)

	t.test("REPORT_CONFLICT conflict mode")
	var report_config: GASInterpreterConfig = H.library_config()
	report_config.library_conflict = GASInterpreterConfig.LibraryConflict.REPORT_CONFLICT
	var report_interp: GASInterpreter = GASInterpreter.create(report_config)
	report_interp.register_function("max", func(_a: Variant, _b: Variant) -> float: return 999.0)
	var report_reload: GASResult = report_interp.reload_libraries()
	t.ok(report_reload.ok)
	t.eq(report_reload.warnings.size(), 1)
	t.ok(report_reload.warnings[0].message.contains("max"))
	var report_result: GASResult = H.evaluate(report_interp, "$x = max(1, 2)")
	t.eq(report_result.symbol_table.get("x", null), 999.0)

	t.test("LIBRARY_WINS conflict mode")
	var library_config: GASInterpreterConfig = H.library_config()
	library_config.library_conflict = GASInterpreterConfig.LibraryConflict.LIBRARY_WINS
	var library_interp: GASInterpreter = GASInterpreter.create(library_config)
	library_interp.register_function("max", func(_a: Variant, _b: Variant) -> float: return 999.0)
	var library_reload: GASResult = library_interp.reload_libraries()
	t.ok(library_reload.ok)
	var library_result: GASResult = H.evaluate(library_interp, "$x = max(1, 2)")
	t.ok(library_result.ok)
	t.eq(library_result.symbol_table.get("x", null), 2.0)


func _library_failures(t) -> void:
	t.test("missing library folder")
	var config: GASInterpreterConfig = H.bare_config()
	config.function_mode = GASInterpreterConfig.FunctionMode.REGISTRY_AND_LIBRARY
	config.auto_load_libraries = true
	config.library_paths = ["user://gas_tests/no_such_library_folder"]
	var interpreter: GASInterpreter = GASInterpreter.create(config)
	var init_result: GASResult = interpreter.get_init_result()
	t.ok(not init_result.ok)
	if init_result.first_error() != null:
		t.eq(init_result.first_error().code, GASError.Code.IO)

	t.test("library without metadata is rejected")
	var dir: String = H.temp_dir("libs_invalid")
	H.write_text(dir.path_join("no_metadata.gd"), "extends RefCounted\n\nfunc helper() -> int:\n    return 1\n")
	var bad_config: GASInterpreterConfig = H.bare_config()
	bad_config.function_mode = GASInterpreterConfig.FunctionMode.REGISTRY_AND_LIBRARY
	bad_config.auto_load_libraries = true
	bad_config.library_paths = [dir]
	var bad_interp: GASInterpreter = GASInterpreter.create(bad_config)
	t.ok(not bad_interp.get_init_result().ok)
	if bad_interp.get_init_result().first_error() != null:
		t.eq(bad_interp.get_init_result().first_error().code, GASError.Code.INVALID_ARGUMENT)
	H.remove_tree(dir)
