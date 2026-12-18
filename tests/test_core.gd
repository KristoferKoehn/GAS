extends RefCounted

const H = preload("res://tests/test_helpers.gd")
const SUITE_NAME := "core"


func run(t) -> void:
	_default_construction(t)
	_enum_access(t)
	_library_loading(t)
	_priority_order(t)
	_statements_and_comments(t)
	_booleans_and_logic(t)
	_strings_and_arrays(t)
	_missing_symbols(t)
	_function_registration(t)
	_external_fallback(t)
	_function_modes(t)
	_dice_determinism(t)
	_signal_and_empty_flush(t)


func _default_construction(t) -> void:
	t.test("default construction")
	var interpreter: GASInterpreter = GASInterpreter.new()
	var init_result: GASResult = interpreter.get_init_result()
	t.ok(init_result.ok, "GASInterpreter.new() must initialize without a configured library path")
	t.eq(init_result.errors.size(), 0)
	t.eq(init_result.warnings.size(), 0)
	t.ok(interpreter.get_profiler() == null)


func _enum_access(t) -> void:
	t.test("enum access and values")
	t.eq(GASInterpreterConfig.FunctionMode.NONE, 0)
	t.eq(GASInterpreterConfig.FunctionMode.REGISTRY_ONLY, 1)
	t.eq(GASInterpreterConfig.FunctionMode.LIBRARY_ONLY, 2)
	t.eq(GASInterpreterConfig.FunctionMode.REGISTRY_AND_LIBRARY, 3)
	t.eq(GASInterpreterConfig.LibraryConflict.REGISTRY_WINS, 0)
	t.eq(GASInterpreterConfig.LibraryConflict.LIBRARY_WINS, 1)
	t.eq(GASInterpreterConfig.LibraryConflict.REPORT_CONFLICT, 2)
	t.eq(GASError.Code.LEXICAL, 0)
	t.eq(GASError.Code.PARSE, 1)
	t.eq(GASError.Code.EVALUATION, 2)
	t.eq(GASError.Code.IO, 3)
	t.eq(GASError.Code.FUNCTION_NOT_FOUND, 4)
	t.eq(GASError.Code.DIVISION_BY_ZERO, 5)
	t.eq(GASError.Code.INVALID_ARGUMENT, 6)
	t.eq(BattleConfiguration.Role.ATTACKER, 0)
	t.eq(BattleConfiguration.Role.DEFENDER, 1)


func _library_loading(t) -> void:
	t.test("GDScript function libraries")
	var interpreter: GASInterpreter = H.library_interpreter()
	var init_result: GASResult = interpreter.get_init_result()
	t.ok(init_result.ok, init_result.first_error().to_string() if not init_result.ok else "")
	for function_name: String in ["max", "min", "clamp", "floor", "ceil", "abs", "d20", "d6", "roll", "advantage", "disadvantage", "sum", "average", "count"]:
		t.ok(interpreter.has_function(function_name), function_name)

	interpreter.enqueue("$x = max(1, 7) + floor(2.9) + abs(-3)")
	var result: GASResult = interpreter.flush()
	t.ok(result.ok, "library calls should succeed")
	t.eq(result.symbol_table.get("x", null), 12.0)

	var empty_paths: GASInterpreterConfig = GASInterpreterConfig.new()
	empty_paths.library_paths = []
	var empty_interpreter: GASInterpreter = GASInterpreter.create(empty_paths)
	t.ok(empty_interpreter.get_init_result().ok, "empty library_paths must be a harmless no-op")


func _priority_order(t) -> void:
	t.test("priority order and stability")
	var interpreter: GASInterpreter = H.bare_interpreter()
	interpreter.set_variable("trace", "")
	interpreter.enqueue('$trace = $trace + "A"', 30)
	interpreter.enqueue('$trace = $trace + "B"', 10)
	interpreter.enqueue('$trace = $trace + "C"', 20)
	var result: GASResult = interpreter.flush()
	t.ok(result.ok)
	t.eq(result.symbol_table.get("trace", ""), "BCA")
	t.eq(result.value, "BCA")

	var stable: GASInterpreter = H.bare_interpreter()
	stable.set_variable("trace", "")
	stable.enqueue('$trace = $trace + "1"', 10)
	stable.enqueue('$trace = $trace + "2"', 10)
	stable.enqueue('$trace = $trace + "3"', 10)
	var stable_result: GASResult = stable.flush()
	t.eq(stable_result.symbol_table.get("trace", ""), "123")


func _statements_and_comments(t) -> void:
	t.test("statement separators, comments, and assignments")
	var interpreter: GASInterpreter = H.bare_interpreter()
	var queued: bool = interpreter.enqueue("$a = 5; $b = $a * 2\n$c = $b - 1 # trailing comment\n// whole-line comment\n\"ignored\"\nd = 4")
	t.ok(queued)
	var result: GASResult = interpreter.flush()
	t.ok(result.ok, result.first_error().to_string() if not result.ok else "")
	t.eq(result.symbol_table.get("a", null), 5.0)
	t.eq(result.symbol_table.get("b", null), 10.0)
	t.eq(result.symbol_table.get("c", null), 9.0)
	t.eq(result.symbol_table.get("d", null), 4.0)
	t.eq(result.value, 4.0)

	var semicolons: GASInterpreter = H.bare_interpreter()
	t.ok(semicolons.enqueue(";;$x = 1;;;$y = 2;"))
	var semi_result: GASResult = semicolons.flush()
	t.ok(semi_result.ok, "empty statements should be ignored")
	t.eq(semi_result.symbol_table.get("x", null), 1.0)
	t.eq(semi_result.symbol_table.get("y", null), 2.0)


func _booleans_and_logic(t) -> void:
	t.test("booleans and logical operators")
	var result: GASResult = H.evaluate(H.bare_interpreter(), "$a = true; $b = false; $c = !$b; $d = $a && $b; $e = $a || $b; $f = not $b")
	t.ok(result.ok)
	t.eq(result.symbol_table.get("a", null), true)
	t.eq(result.symbol_table.get("b", null), false)
	t.eq(result.symbol_table.get("c", null), true)
	t.eq(result.symbol_table.get("d", null), false)
	t.eq(result.symbol_table.get("e", null), true)
	t.eq(result.symbol_table.get("f", null), true)

	var result2: GASResult = H.evaluate(H.bare_interpreter(), "$x = $missing == 0 and not false")
	t.ok(result2.ok)
	t.eq(result2.symbol_table.get("x", null), true)


func _strings_and_arrays(t) -> void:
	t.test("strings, arrays, equality")
	var source: String = '$text = "line1\\nline2\\t\\"quoted\\"\\\\"; $joined = "a" + "b"; $arr = [1, 2, 3,]; $total = sum($arr); $n = count($arr); $avg = average($arr); $same = [1, 2] == [1, 2]; $different = [1, 2] != [1, 3]; $mixed = 1 == "1"'
	var result: GASResult = H.evaluate(H.library_interpreter(), source)
	t.ok(result.ok, result.first_error().to_string() if not result.ok else "")
	t.eq(result.symbol_table.get("text", null), "line1\nline2\t\"quoted\"\\")
	t.eq(result.symbol_table.get("joined", null), "ab")
	t.eq(result.symbol_table.get("total", null), 6.0)
	t.eq(result.symbol_table.get("n", null), 3)
	t.eq(result.symbol_table.get("avg", null), 2.0)
	t.eq(result.symbol_table.get("same", null), true)
	t.eq(result.symbol_table.get("different", null), true)
	t.eq(result.symbol_table.get("mixed", null), false)

	var arrays: GASResult = H.evaluate(H.library_interpreter(), "$cat = [1, 2] + [3]; $empty = []")
	t.ok(arrays.ok)
	t.eq(arrays.symbol_table.get("cat", null), [1.0, 2.0, 3.0])
	t.eq(arrays.symbol_table.get("empty", null), [])


func _missing_symbols(t) -> void:
	t.test("missing symbols")
	var interpreter: GASInterpreter = H.bare_interpreter()
	interpreter.set_variable("strength", 14.0)
	interpreter.enqueue("$out = strength + $missing")
	var result: GASResult = interpreter.flush()
	t.ok(result.ok)
	t.eq(result.symbol_table.get("out", null), 14.0)
	t.eq(interpreter.get_variable("missing"), 0)
	t.eq(interpreter.has_variable("missing"), false)

	var config: GASInterpreterConfig = H.bare_config()
	config.missing_symbol_is_error = true
	config.default_missing_symbol = 1
	var strict: GASInterpreter = GASInterpreter.create(config)
	strict.enqueue("$out = $missing")
	var strict_result: GASResult = strict.flush()
	t.ok(not strict_result.ok)
	t.eq(strict_result.first_error().code, GASError.Code.EVALUATION)
	t.ok(strict_result.first_error().line > 0)
	t.ok(strict_result.first_error().column > 0)
	t.is_nullish(strict_result.value)
	t.is_nullish(strict.get_variable("missing"))
	t.eq(strict.has_variable("out"), false)


func _function_registration(t) -> void:
	t.test("explicit function registration")
	var interpreter: GASInterpreter = H.bare_interpreter()
	interpreter.register_function("triple", func(value: float) -> float: return value * 3.0)
	interpreter.register_functions({
		"quad": func(value: float) -> float: return value * 4.0,
		"negate": func(value: float) -> float: return -value,
	})
	t.ok(interpreter.has_function("triple"))
	t.ok(interpreter.has_function("quad"))
	var result: GASResult = H.evaluate(interpreter, "$x = triple(2) + quad(3) + negate(1)")
	t.ok(result.ok, result.first_error().to_string() if not result.ok else "")
	t.eq(result.symbol_table.get("x", null), 17.0)

	interpreter.clear_functions()
	t.ok(not interpreter.has_function("triple"))
	var missing: GASResult = H.evaluate(interpreter, "$x = triple(2)")
	t.ok(not missing.ok)
	t.eq(missing.first_error().code, GASError.Code.FUNCTION_NOT_FOUND)


func _external_fallback(t) -> void:
	t.test("external fallback")
	var config: GASInterpreterConfig = H.bare_config()
	config.function_mode = GASInterpreterConfig.FunctionMode.NONE
	config.enable_external_fallback = true
	config.external_call_handler = func(name: String, args: Array) -> Variant: return "%s:%d" % [name, args.size()]
	var interpreter: GASInterpreter = GASInterpreter.create(config)
	var result: GASResult = H.evaluate(interpreter, '$value = anything(1, 2, 3)')
	t.ok(result.ok, result.first_error().to_string() if not result.ok else "")
	t.eq(result.symbol_table.get("value", null), "anything:3")

	var disabled_config: GASInterpreterConfig = H.bare_config()
	disabled_config.function_mode = GASInterpreterConfig.FunctionMode.NONE
	var disabled: GASInterpreter = GASInterpreter.create(disabled_config)
	var missing: GASResult = H.evaluate(disabled, '$value = anything(1)')
	t.ok(not missing.ok)
	t.eq(missing.first_error().code, GASError.Code.FUNCTION_NOT_FOUND)


func _function_modes(t) -> void:
	t.test("function modes and precedence")
	var library_only_config: GASInterpreterConfig = H.library_config()
	library_only_config.function_mode = GASInterpreterConfig.FunctionMode.LIBRARY_ONLY
	var library_only: GASInterpreter = GASInterpreter.create(library_only_config)
	library_only.register_function("triple", func(value: float) -> float: return value * 3.0)
	t.ok(library_only.has_function("max"))
	t.ok(not library_only.has_function("triple"))
	var explicit_ignored: GASResult = H.evaluate(library_only, "$x = triple(2)")
	t.ok(not explicit_ignored.ok)
	t.eq(explicit_ignored.first_error().code, GASError.Code.FUNCTION_NOT_FOUND)
	var library_used: GASResult = H.evaluate(library_only, "$x = max(1, 5)")
	t.ok(library_used.ok)

	var registry_config: GASInterpreterConfig = H.bare_config()
	registry_config.library_paths = [H.LIB_PATH]
	var registry_only: GASInterpreter = GASInterpreter.create(registry_config)
	registry_only.register_function("max", func(_a: Variant, _b: Variant) -> float: return 999.0)
	var explicit_used: GASResult = H.evaluate(registry_only, "$x = max(1, 2)")
	t.ok(explicit_used.ok)
	t.eq(explicit_used.symbol_table.get("x", null), 999.0)
	var library_ignored: GASResult = H.evaluate(registry_only, "$x = d20()")
	t.ok(not library_ignored.ok)

	var both: GASInterpreter = H.library_interpreter()
	both.register_function("max", func(_a: Variant, _b: Variant) -> float: return 999.0)
	var both_result: GASResult = H.evaluate(both, "$x = max(1, 2)")
	t.eq(both_result.symbol_table.get("x", null), 999.0)
	both.clear_functions()
	var fallback_to_library: GASResult = H.evaluate(both, "$x = max(1, 2)")
	t.eq(fallback_to_library.symbol_table.get("x", null), 2.0)


func _dice_determinism(t) -> void:
	t.test("seeded dice and shared library RNG")
	var first: GASInterpreter = H.library_interpreter(12345)
	var second: GASInterpreter = H.library_interpreter(12345)
	var r1: GASResult = H.evaluate(first, "$roll = d20() + 2d6 + d6()")
	var r2: GASResult = H.evaluate(second, "$roll = d20() + 2d6 + d6()")
	t.ok(r1.ok and r2.ok)
	t.eq(r1.symbol_table.get("roll", null), r2.symbol_table.get("roll", null))

	var third: GASInterpreter = H.library_interpreter(12345)
	var fourth: GASInterpreter = H.library_interpreter(12345)
	var direct1: GASResult = H.evaluate(third, "$roll = 2d6 + 2d4")
	var direct2: GASResult = H.evaluate(fourth, "$roll = 2d6 + 2d4")
	t.ok(direct1.ok and direct2.ok)
	t.eq(direct1.symbol_table.get("roll", null), direct2.symbol_table.get("roll", null))
	t.ok(direct1.symbol_table.get("roll", 0) >= 4 and direct1.symbol_table.get("roll", 0) <= 20)


func _signal_and_empty_flush(t) -> void:
	t.test("evaluation_failed signal and empty flush")
	var interpreter: GASInterpreter = H.bare_interpreter()
	var seen: Array = []
	interpreter.evaluation_failed.connect(func(result: GASResult) -> void: seen.append(result))
	var empty_result: GASResult = interpreter.flush()
	t.ok(empty_result.ok)
	t.eq(empty_result.value, null)
	t.eq(seen.size(), 0)

	interpreter.enqueue("$x = 1 / 0")
	var failed: GASResult = interpreter.flush()
	t.ok(not failed.ok)
	t.eq(seen.size(), 1)
	t.eq(seen[0], failed)

	interpreter.enqueue("$x = 1")
	var succeeded: GASResult = interpreter.flush()
	t.ok(succeeded.ok)
	t.eq(seen.size(), 1)
