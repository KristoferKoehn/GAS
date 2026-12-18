extends RefCounted

const LIB_PATH: String = "res://addons/gas/function_libraries"
const TEMP_ROOT: String = "user://gas_tests"


static func library_config(seed_value: int = 7) -> GASInterpreterConfig:
	var config: GASInterpreterConfig = GASInterpreterConfig.new()
	config.function_mode = GASInterpreterConfig.FunctionMode.REGISTRY_AND_LIBRARY
	config.library_paths = [LIB_PATH]
	config.rng.seed = seed_value
	return config


static func library_interpreter(seed_value: int = 7) -> GASInterpreter:
	return GASInterpreter.create(library_config(seed_value))


static func bare_config() -> GASInterpreterConfig:
	var config: GASInterpreterConfig = GASInterpreterConfig.new()
	config.function_mode = GASInterpreterConfig.FunctionMode.REGISTRY_ONLY
	config.auto_load_libraries = false
	config.rng.seed = 7
	return config


static func bare_interpreter() -> GASInterpreter:
	return GASInterpreter.create(bare_config())


static func evaluate(interpreter: GASInterpreter, source: String) -> GASResult:
	interpreter.clear_queue()
	interpreter.clear_variables()
	return enqueue_and_flush(interpreter, source)


static func enqueue_and_flush(interpreter: GASInterpreter, source: String) -> GASResult:
	interpreter.enqueue(source)
	return interpreter.flush()


static func ensure_dir(path: String) -> void:
	var global_path: String = ProjectSettings.globalize_path(path)
	if not DirAccess.dir_exists_absolute(global_path):
		DirAccess.make_dir_recursive_absolute(global_path)


static func write_text(path: String, text: String) -> void:
	ensure_dir(path.get_base_dir())
	var file: FileAccess = FileAccess.open(path, FileAccess.WRITE)
	file.store_string(text)
	file.close()


static func remove_tree(path: String) -> void:
	var dir: DirAccess = DirAccess.open(path)
	if dir == null:
		return
	dir.list_dir_begin()
	var name: String = dir.get_next()
	while name != "":
		if name != "." and name != "..":
			var child: String = path.path_join(name)
			if dir.current_is_dir():
				remove_tree(child)
			else:
				DirAccess.remove_absolute(ProjectSettings.globalize_path(child))
		name = dir.get_next()
	dir.list_dir_end()
	DirAccess.remove_absolute(ProjectSettings.globalize_path(path))


static func clean_temp() -> void:
	if DirAccess.dir_exists_absolute(ProjectSettings.globalize_path(TEMP_ROOT)):
		remove_tree(TEMP_ROOT)


static func temp_dir(name: String) -> String:
	var path: String = TEMP_ROOT.path_join(name)
	remove_tree(path)
	ensure_dir(path)
	return path
