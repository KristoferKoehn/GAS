extends RefCounted

const H = preload("res://tests/test_helpers.gd")
const SUITE_NAME := "battle-and-profiler"


func run(t) -> void:
	_battle_demo(t)
	_battle_result_accessors(t)
	_battle_statement_first_ordering(t)
	_battle_failures(t)
	_profiler_counters(t)
	_profiler_snapshot_and_reset(t)
	_config_freeze(t)


func _demo_battle(seed_value: int) -> Dictionary:
	var config: GASInterpreterConfig = H.library_config(seed_value)
	var interpreter: GASInterpreter = GASInterpreter.create(config)

	var attacker: Entity = Entity.create("goblin", {
		"strength": 14.0,
		"wisdom": 8.0,
		"intelligence": 6.0,
	}, [
		"[10] $physical = $strength + 2d6 # longsword",
		"[10] $fire = $wisdom * $intelligence # firebolt",
		"[10] $ice = $intelligence + 2d4 # ice lance",
	])

	var defender: Entity = Entity.create("guard", {
		"resistance": 4.0,
		"fire_resistance": 0.10,
	}, [
		"[20] $physical = $physical * 0.85 # chainmail",
		"[20] $fire = $fire * (1 - $fire_resistance) # amulet of flame warding",
	])

	var battle_config: BattleConfiguration = BattleConfiguration.new()
	battle_config.calculator_path = "res://addons/gas/gas_scripts/calculator.gas"
	battle_config.attacker_stats = {
		"strength": "strength",
		"wisdom": "wisdom",
		"intelligence": "intelligence",
	}
	battle_config.defender_stats = {
		"resistance": "resistance",
		"fire_resistance": "fire_resistance",
	}
	battle_config.functions = {
		"attack_stat": BattleConfiguration.Role.ATTACKER,
		"defense_stat": BattleConfiguration.Role.DEFENDER,
	}

	var context: BattleContext = BattleContext.create(attacker, defender, battle_config, interpreter)
	var result: BattleResult = context.run()
	return {
		"result": result,
		"interpreter": interpreter,
		"context": context,
	}


func _battle_demo(t) -> void:
	t.test("battle demo is deterministic for a fixed seed")
	var first: Dictionary = _demo_battle(7)
	var second: Dictionary = _demo_battle(7)
	var first_result: BattleResult = first["result"]
	var second_result: BattleResult = second["result"]
	t.ok(first_result.get_ok(), _battle_errors(first_result))
	t.ok(second_result.get_ok(), _battle_errors(second_result))
	var first_symbols: Dictionary = first_result.get_symbols()
	var second_symbols: Dictionary = second_result.get_symbols()
	t.eq(first_symbols.get("final_damage", null), second_symbols.get("final_damage", null))
	t.eq(first_symbols, second_symbols)

	t.approx(first_symbols.get("fire", null), 43.2)
	var physical: float = float(first_symbols.get("physical", 0.0))
	var fire: float = float(first_symbols.get("fire", 0.0))
	var ice: float = float(first_symbols.get("ice", 0.0))
	t.ok(ice >= 8.0 and ice <= 14.0, "ice damage should be 6 plus 2d4")
	t.approx(first_symbols.get("total", null), physical + fire + ice)
	t.approx(first_symbols.get("final_damage", null), physical + fire + ice)
	t.ok(physical > 0.0 and physical < 14.0 + 12.0 - 4.0, "physical should be mitigated by armor and resistance")

	var interpreter: GASInterpreter = first["interpreter"]
	t.test("battle role function accessors")
	interpreter.enqueue('$check = attack_stat("strength") + defense_stat("resistance")')
	var accessor_result: GASResult = interpreter.flush()
	t.ok(accessor_result.ok, accessor_result.first_error().to_string() if not accessor_result.ok else "")
	t.eq(accessor_result.symbol_table.get("check", null), 18.0)
	interpreter.enqueue('$check = attack_stat("wisdom")')
	accessor_result = interpreter.flush()
	t.eq(accessor_result.symbol_table.get("check", null), 8.0)


func _battle_result_accessors(t) -> void:
	t.test("BattleResult accessors and null safety")
	var empty_result: BattleResult = BattleResult.new()
	t.ok(not empty_result.get_ok())
	t.eq(empty_result.get_symbols(), {})
	t.eq(empty_result.get_errors(), [])
	t.eq(empty_result.get_warnings(), [])
	t.is_nullish(empty_result.get_gas_result())

	var interpreter: GASInterpreter = H.bare_interpreter()
	interpreter.enqueue("$x = 1")
	var gas_result: GASResult = interpreter.flush()
	var wrapped: BattleResult = BattleResult.new()
	wrapped.gas_result = gas_result
	t.ok(wrapped.get_ok())
	t.eq(wrapped.get_symbols().get("x", null), 1.0)
	t.eq(wrapped.get_errors().size(), 0)


func _battle_statement_first_ordering(t) -> void:
	t.test("statements run before the calculator for equal priorities")
	var dir: String = H.temp_dir("battle_order")
	var calculator_path: String = dir.path_join("calculator.gas")
	H.write_text(calculator_path, "[10]\n$trace = $trace + \"c\"\n[30]\n$trace = $trace + \"C\"\n")

	var attacker: Entity = Entity.create("attacker", {}, [
		"[0] $trace = \"\"",
		"[10] $trace = $trace + \"s\"",
		"[30] $trace = $trace + \"S\"",
	])
	var defender: Entity = Entity.create("defender", {}, [])
	var battle_config: BattleConfiguration = BattleConfiguration.new()
	battle_config.calculator_path = calculator_path
	var interpreter: GASInterpreter = H.bare_interpreter()
	var result: BattleResult = BattleContext.create(attacker, defender, battle_config, interpreter).run()
	t.ok(result.get_ok(), _battle_errors(result))
	t.eq(result.get_symbols().get("trace", null), "scSC")
	H.remove_tree(dir)


func _battle_failures(t) -> void:
	t.test("malformed entity statements fail the battle")
	var interpreter: GASInterpreter = H.bare_interpreter()
	var attacker: Entity = Entity.create("broken", {}, ["[10] $damage = (1 + 2"])
	var defender: Entity = Entity.create("guard", {}, [])
	var battle_config: BattleConfiguration = BattleConfiguration.new()
	var result: BattleResult = BattleContext.create(attacker, defender, battle_config, interpreter).run()
	t.ok(not result.get_ok())
	t.ok(result.get_errors().size() >= 1)
	if result.get_errors().size() > 0:
		t.eq(result.get_errors()[0].code, GASError.Code.PARSE)

	t.test("incomplete BattleContext fails gracefully")
	var empty_context: BattleContext = BattleContext.new()
	var empty_result: BattleResult = empty_context.run()
	t.ok(not empty_result.get_ok())
	t.ok(empty_result.get_errors().size() >= 1)
	if empty_result.get_errors().size() > 0:
		t.eq(empty_result.get_errors()[0].code, GASError.Code.INVALID_ARGUMENT)


func _profiler_counters(t) -> void:
	t.test("profiler counters and cache limits")
	var profiler: GASProfiler = GASProfiler.new()
	var config: GASInterpreterConfig = H.bare_config()
	config.profiler = profiler
	config.ast_cache_limit = 2
	config.file_cache_limit = 2
	var interpreter: GASInterpreter = GASInterpreter.create(config)
	t.eq(interpreter.get_profiler(), profiler)

	interpreter.enqueue("$a = 1")
	interpreter.enqueue("$b = 2")
	interpreter.enqueue("$c = 3")
	var first: GASResult = interpreter.flush()
	t.ok(first.ok)
	t.eq(profiler.flush_count, 1)
	t.eq(profiler.flush_usec > 0, true)
	t.eq(profiler.enqueue_count, 3)
	t.eq(profiler.evaluate_count, 3)
	t.eq(profiler.parse_count, 3)
	t.eq(profiler.ast_cache_misses, 3)
	t.eq(profiler.ast_cache_hits, 0)
	t.eq(profiler.ast_cache_size, 2)
	t.eq(profiler.max_queue_depth, 3)
	t.eq(profiler.symbol_count, 3)
	t.eq(profiler.error_count, 0)
	t.eq(profiler.warning_count, 0)

	# "$a = 1" was evicted from the two-entry cache; the first requeue misses
	# and the second one hits.
	interpreter.enqueue("$a = 1")
	interpreter.enqueue("$a = 1")
	var second: GASResult = interpreter.flush()
	t.ok(second.ok)
	t.eq(profiler.flush_count, 2)
	t.eq(profiler.enqueue_count, 5)
	t.eq(profiler.evaluate_count, 5)
	t.eq(profiler.parse_count, 5)
	t.eq(profiler.ast_cache_misses, 4)
	t.eq(profiler.ast_cache_hits, 1)
	t.eq(profiler.ast_cache_size, 2)
	t.eq(profiler.max_queue_depth, 3)

	interpreter.clear_queue()
	interpreter.enqueue("$bad = 1 / 0")
	var failed: GASResult = interpreter.flush()
	t.ok(not failed.ok)
	t.eq(profiler.error_count, 1)
	t.eq(profiler.flush_count, 3)

	interpreter.clear_cache()
	t.eq(profiler.ast_cache_size, 2)
	var after_clear: GASResult = interpreter.flush()
	t.ok(after_clear.ok)
	t.eq(profiler.ast_cache_size, 0)


func _profiler_snapshot_and_reset(t) -> void:
	t.test("profiler snapshot and reset")
	var profiler: GASProfiler = GASProfiler.new()
	var config: GASInterpreterConfig = H.bare_config()
	config.profiler = profiler
	var interpreter: GASInterpreter = GASInterpreter.create(config)
	interpreter.enqueue("$x = 1")
	var result: GASResult = interpreter.flush()
	t.ok(result.ok)

	var snapshot: GASProfilerSnapshot = profiler.snapshot()
	t.eq(snapshot.flush_count, 1)
	t.eq(snapshot.evaluate_count, 1)
	t.eq(snapshot.parse_count, 1)
	t.eq(snapshot.ast_cache_hits, 0)
	t.eq(snapshot.ast_cache_misses, 1)
	t.eq(snapshot.symbol_count, 1)
	t.eq(snapshot.max_queue_depth, 1)
	t.ok(snapshot.parse_usec > 0)

	profiler.reset()
	t.eq(profiler.flush_count, 0)
	t.eq(profiler.evaluate_count, 0)
	t.eq(profiler.parse_count, 0)
	t.eq(profiler.ast_cache_misses, 0)
	t.eq(profiler.symbol_count, 0)
	t.eq(snapshot.flush_count, 1, "snapshots must not change when the live profiler is reset")
	t.eq(profiler.snapshot().flush_count, 0)


func _config_freeze(t) -> void:
	t.test("configuration freezes after interpreter creation")
	var config: GASInterpreterConfig = H.library_config(11)
	t.ok(not config.is_frozen())
	var interpreter: GASInterpreter = GASInterpreter.create(config)
	t.ok(config.is_frozen())
	t.eq(config.rng.seed, 11)
	t.eq(interpreter.get_init_result().ok, true)

	var config2: GASInterpreterConfig = GASInterpreterConfig.new()
	t.eq(config2.function_mode, GASInterpreterConfig.FunctionMode.REGISTRY_AND_LIBRARY)
	t.eq(config2.auto_load_libraries, true)
	t.eq(config2.library_search_recursive, true)
	t.eq(config2.library_conflict, GASInterpreterConfig.LibraryConflict.REGISTRY_WINS)
	t.eq(config2.enable_external_fallback, false)
	t.eq(config2.default_missing_symbol, 0)
	t.eq(config2.missing_symbol_is_error, false)
	t.eq(config2.ast_cache_limit, 256)
	t.eq(config2.file_cache_limit, 64)
	t.eq(config2.max_expression_depth, 256)
	t.eq(config2.max_dice_count, 1000)
	t.ok(config2.rng != null)


func _battle_errors(result: BattleResult) -> String:
	var errors: Array = result.get_errors()
	if errors.is_empty():
		return ""
	return errors[0].to_string()
