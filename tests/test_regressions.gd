extends RefCounted

const H = preload("res://tests/test_helpers.gd")
const SUITE_NAME := "regressions"


func run(t) -> void:
	_malformed_inputs(t)
	_atomic_block_enqueue(t)
	_newline_statement_rules(t)
	_literals_and_string_comparison(t)
	_precedence(t)
	_short_circuit(t)
	_runtime_type_errors(t)
	_function_argument_validation(t)
	_division_and_modulo(t)
	_error_locations_and_value(t)
	_resource_limits(t)
	_deep_snapshots(t)
	_comment_only_blocks(t)
	_error_to_string(t)


func _malformed_inputs(t) -> void:
	var cases: Array[Dictionary] = [
		{"name": "missing closing parenthesis", "source": "$x = (1 + 2"},
		{"name": "dangling operator", "source": "$x = 1 +"},
		{"name": "unterminated string", "source": "$x = \"abc"},
		{"name": "missing separator", "source": "$x = 1 2"},
		{"name": "lexical junk", "source": "$x = 1 @ 2"},
		{"name": "unexpected closing parenthesis", "source": "$x = )"},
		{"name": "missing function parenthesis", "source": "$x = max(1, 2"},
		{"name": "invalid array", "source": "$x = [1, 2"},
		{"name": "empty grouping", "source": "$x = ()"},
		{"name": "invalid chained assignment target", "source": "$x = 1 = 2"},
		{"name": "missing array element", "source": "$x = [1, , 2]"},
		{"name": "empty call argument", "source": "$x = max(, 1)"},
		{"name": "broken exponent", "source": "$x = 1e"},
		{"name": "broken dice literal", "source": "$x = 2d"},
		{"name": "unknown string escape", "source": "$x = \"a\\q\""},
		{"name": "unsupported indexing", "source": "$x = [1, 2][0]"},
	]
	var interpreter: GASInterpreter = H.bare_interpreter()
	for case_data: Dictionary in cases:
		t.test("fail closed: %s" % case_data["name"])
		interpreter.clear_queue()
		interpreter.clear_variables()
		var source: String = case_data["source"]
		var queued: bool = interpreter.enqueue(source)
		t.ok(not queued, "enqueue must reject malformed input")
		var result: GASResult = interpreter.flush()
		t.ok(not result.ok)
		t.ok(result.errors.size() >= 1)
		if result.first_error() != null:
			var error: GASError = result.first_error()
			t.ok(error.code == GASError.Code.PARSE or error.code == GASError.Code.LEXICAL)
			t.ok(error.line > 0 and error.column > 0, error.to_string())
			t.eq(error.source, source)
		t.is_nullish(result.value)
		t.eq(interpreter.get_symbol_count(), 0)

	t.test("empty and comment-only direct enqueue")
	for source: String in ["", "   # only a comment\n"]:
		interpreter.clear_queue()
		interpreter.clear_variables()
		t.ok(not interpreter.enqueue(source))
		var empty_result: GASResult = interpreter.flush()
		t.ok(not empty_result.ok)
		t.ok(empty_result.errors.size() >= 1)
		t.is_nullish(empty_result.value)


func _atomic_block_enqueue(t) -> void:
	t.test("enqueue_blocks is atomic")
	var interpreter: GASInterpreter = H.bare_interpreter()
	var queued: bool = interpreter.enqueue_blocks("[10]\n$good = 1\n[20]\n$bad = (1 + 2")
	t.ok(not queued)
	var result: GASResult = interpreter.flush()
	t.ok(not result.ok)
	t.ok(result.errors.size() >= 1)
	t.eq(interpreter.has_variable("good"), false, "valid blocks must not be queued when another block fails")
	t.eq(interpreter.has_variable("bad"), false)


func _newline_statement_rules(t) -> void:
	t.test("newlines terminate statements")
	var result: GASResult = H.enqueue_and_flush(H.bare_interpreter(), "$a = 10\n-2\n$b = 3")
	t.ok(result.ok, result.first_error().to_string() if not result.ok else "")
	t.eq(result.symbol_table.get("a", null), 10.0)
	t.eq(result.symbol_table.get("b", null), 3.0)
	t.eq(result.value, 3.0)

	var not_result: GASResult = H.enqueue_and_flush(H.bare_interpreter(), "$a = 1\nnot $b")
	t.ok(not_result.ok, not_result.first_error().to_string() if not not_result.ok else "")
	t.eq(not_result.symbol_table.get("a", null), 1.0)
	t.eq(not_result.value, true)

	var continued: GASResult = H.enqueue_and_flush(H.bare_interpreter(), "$x = 1 +\n2")
	t.ok(continued.ok, continued.first_error().to_string() if not continued.ok else "")
	t.eq(continued.symbol_table.get("x", null), 3.0)

	var multiline: String = "$arr = [\n  1,\n  2,\n]\n$total = sum(\n  $arr\n)\n$wrapped = (\n  1 +\n  2\n)"
	var multiline_result: GASResult = H.enqueue_and_flush(H.library_interpreter(), multiline)
	t.ok(multiline_result.ok, multiline_result.first_error().to_string() if not multiline_result.ok else "")
	t.eq(multiline_result.symbol_table.get("arr", null), [1.0, 2.0])
	t.eq(multiline_result.symbol_table.get("total", null), 3.0)
	t.eq(multiline_result.symbol_table.get("wrapped", null), 3.0)


func _literals_and_string_comparison(t) -> void:
	t.test("numeric literal forms and string ordering")
	var result: GASResult = H.evaluate(H.bare_interpreter(), "$edge = .5 + 1. + 1e2; $less = \"a\" < \"b\"; $greater = \"b\" >= \"a\"; $eq = 1e3 == 1000")
	t.ok(result.ok, result.first_error().to_string() if not result.ok else "")
	t.approx(result.symbol_table.get("edge", null), 101.5)
	t.eq(result.symbol_table.get("less", null), true)
	t.eq(result.symbol_table.get("greater", null), true)
	t.eq(result.symbol_table.get("eq", null), true)


func _precedence(t) -> void:
	t.test("operator precedence")
	var source: String = "$a = 1 or 0 and 0; $b = not 1 == 2; $c = -2 ^ 2; $d = 2 ^ 3 ^ 2; $e = 2 * 3 ^ 2; $f = not false and false; $g = 1 == 1 and 2 == 2; $h = -2 * 3"
	var result: GASResult = H.evaluate(H.bare_interpreter(), source)
	t.ok(result.ok, result.first_error().to_string() if not result.ok else "")
	t.eq(result.symbol_table.get("a", null), true, "AND must bind tighter than OR")
	t.eq(result.symbol_table.get("b", null), true, "not must bind looser than ==")
	t.eq(result.symbol_table.get("c", null), -4.0, "unary minus must bind looser than ^")
	t.eq(result.symbol_table.get("d", null), 512.0)
	t.eq(result.symbol_table.get("e", null), 18.0)
	t.eq(result.symbol_table.get("f", null), false)
	t.eq(result.symbol_table.get("g", null), true)
	t.eq(result.symbol_table.get("h", null), -6.0)


func _short_circuit(t) -> void:
	t.test("logical operators short-circuit")
	var interpreter: GASInterpreter = H.bare_interpreter()
	interpreter.clear_queue()
	interpreter.clear_variables()
	interpreter.set_variable("zero", 0)
	var source: String = "$a = $zero != 0 and 1 / $zero > 0; $b = $zero == 0 or 1 / $zero > 0; $c = false and missing_call(); $d = true or missing_call()"
	var queued: bool = interpreter.enqueue(source)
	var result: GASResult = interpreter.flush()
	t.ok(queued)
	t.ok(result.ok, result.first_error().to_string() if not result.ok else "")
	t.eq(result.symbol_table.get("a", null), false)
	t.eq(result.symbol_table.get("b", null), true)
	t.eq(result.symbol_table.get("c", null), false)
	t.eq(result.symbol_table.get("d", null), true)


func _runtime_type_errors(t) -> void:
	var cases: Array[Dictionary] = [
		{"name": "string minus number", "source": "$x = \"a\" - 1"},
		{"name": "array plus number", "source": "$x = [1, 2] + 3"},
		{"name": "boolean ordering", "source": "$x = true < 1"},
		{"name": "string times number", "source": "$x = \"a\" * 2"},
		{"name": "unary minus on string", "source": "$x = -\"a\""},
	]
	for case_data: Dictionary in cases:
		t.test("captured runtime error: %s" % case_data["name"])
		var interpreter: GASInterpreter = H.bare_interpreter()
		var source: String = case_data["source"]
		var queued: bool = interpreter.enqueue(source)
		t.ok(queued, "source has valid syntax and should enqueue")
		var result: GASResult = interpreter.flush()
		t.ok(not result.ok)
		t.eq(result.errors.size(), 1)
		if result.first_error() != null:
			var error: GASError = result.first_error()
			t.eq(error.code, GASError.Code.EVALUATION)
			t.ok(error.line > 0 and error.column > 0, error.to_string())
			t.eq(error.source, source)
		t.is_nullish(result.value)
		t.eq(interpreter.has_variable("x"), false, "failed assignments must not write a variable")

	t.test("cross-type equality is defined instead of erroring")
	var equality: GASResult = H.evaluate(H.bare_interpreter(), "$a = true == 1; $b = \"1\" != 1; $c = 1 == 1.0")
	t.ok(equality.ok, equality.first_error().to_string() if not equality.ok else "")
	t.eq(equality.symbol_table.get("a", null), false)
	t.eq(equality.symbol_table.get("b", null), true)
	t.eq(equality.symbol_table.get("c", null), true)


func _function_argument_validation(t) -> void:
	var cases: Array[Dictionary] = [
		{"name": "too few arguments", "source": "$x = max(1)"},
		{"name": "too many arguments", "source": "$x = max(1, 2, 3)"},
		{"name": "wrong argument type", "source": "$x = sum(5)"},
	]
	for case_data: Dictionary in cases:
		t.test("function validation: %s" % case_data["name"])
		var interpreter: GASInterpreter = H.library_interpreter()
		var queued: bool = interpreter.enqueue(case_data["source"])
		t.ok(queued)
		var result: GASResult = interpreter.flush()
		t.ok(not result.ok, "invalid call must not be silently accepted")
		if result.first_error() != null:
			t.eq(result.first_error().code, GASError.Code.INVALID_ARGUMENT, result.first_error().message)
		t.eq(interpreter.has_variable("x"), false)


func _division_and_modulo(t) -> void:
	t.test("numeric division and modulo")
	var source: String = "$a = floor(5.5) / floor(2.5); $b = floor(5.5) / 2; $c = 5.5 % 2.9; $d = 5.5 % 0.5; $e = 5 / 2"
	var result: GASResult = H.evaluate(H.library_interpreter(), source)
	t.ok(result.ok, result.first_error().to_string() if not result.ok else "")
	t.approx(result.symbol_table.get("a", null), 2.5, 0.000001, "integer operands must not trigger integer division")
	t.approx(result.symbol_table.get("b", null), 2.5)
	t.approx(result.symbol_table.get("c", null), 2.6)
	t.approx(result.symbol_table.get("d", null), 0.0)
	t.approx(result.symbol_table.get("e", null), 2.5)
	t.eq(typeof(result.symbol_table.get("a", null)), TYPE_FLOAT)

	for bad_source: String in ["$x = 1 / 0", "$x = 1 % 0", "$x = 1.0 / 0.0"]:
		t.test("zero divisor: %s" % bad_source)
		var interpreter: GASInterpreter = H.bare_interpreter()
		interpreter.enqueue(bad_source)
		var bad_result: GASResult = interpreter.flush()
		t.ok(not bad_result.ok)
		if bad_result.first_error() != null:
			t.eq(bad_result.first_error().code, GASError.Code.DIVISION_BY_ZERO)
		t.is_nullish(bad_result.value)
		t.eq(interpreter.has_variable("x"), false)


func _error_locations_and_value(t) -> void:
	t.test("evaluation error locations and queue continuation")
	var interpreter: GASInterpreter = H.bare_interpreter()
	interpreter.enqueue("$a = 1")
	interpreter.enqueue("$bad = 1 / 0")
	interpreter.enqueue("$b = 2")
	var result: GASResult = interpreter.flush()
	t.ok(not result.ok)
	t.eq(result.errors.size(), 1)
	t.is_nullish(result.value, "value must be null when any queued expression fails")
	t.eq(result.symbol_table.get("a", null), 1.0)
	t.eq(result.symbol_table.get("b", null), 2.0)
	t.eq(result.symbol_table.has("bad"), false)

	var source: String = "$x = 1\n$y = 1 / 0"
	var located: GASResult = H.evaluate(H.bare_interpreter(), source)
	t.ok(not located.ok)
	var error: GASError = located.first_error()
	t.eq(error.line, 2)
	t.ok(error.column > 0)
	t.eq(error.source, source)
	t.ok(error.message.contains("Division by zero"))

	var parse_source: String = "$x = (1 +\n2"
	var parse_interpreter: GASInterpreter = H.bare_interpreter()
	t.ok(not parse_interpreter.enqueue(parse_source))
	var parse_result: GASResult = parse_interpreter.flush()
	t.ok(not parse_result.ok)
	t.ok(parse_result.first_error().line > 0)
	t.eq(parse_result.first_error().source, parse_source)


func _resource_limits(t) -> void:
	t.test("dice limit")
	var dice_config: GASInterpreterConfig = H.bare_config()
	dice_config.max_dice_count = 2
	var dice_interpreter: GASInterpreter = GASInterpreter.create(dice_config)
	dice_interpreter.enqueue("$r = 3d6")
	var too_many: GASResult = dice_interpreter.flush()
	t.ok(not too_many.ok)
	if too_many.first_error() != null:
		t.eq(too_many.first_error().code, GASError.Code.EVALUATION)
		t.ok(too_many.first_error().message.contains("Dice limit"))
	t.eq(dice_interpreter.has_variable("r"), false)

	dice_interpreter.enqueue("$r = 2d6")
	var allowed: GASResult = dice_interpreter.flush()
	t.ok(allowed.ok, allowed.first_error().to_string() if not allowed.ok else "")

	dice_interpreter.enqueue("$r = 2d6 + 1d6")
	var accumulated: GASResult = dice_interpreter.flush()
	t.ok(not accumulated.ok, "the dice limit applies to the whole evaluation")

	t.test("expression depth limit")
	var depth_config: GASInterpreterConfig = H.bare_config()
	depth_config.max_expression_depth = 8
	var depth_interpreter: GASInterpreter = GASInterpreter.create(depth_config)
	var chain_queued: bool = depth_interpreter.enqueue("$x = 1+1+1+1+1+1+1+1+1+1")
	t.ok(not chain_queued)
	var chain_result: GASResult = depth_interpreter.flush()
	t.ok(not chain_result.ok)
	var shallow: GASResult = H.evaluate(depth_interpreter, "$x = 1 + 2")
	t.ok(shallow.ok, shallow.first_error().to_string() if not shallow.ok else "")

	depth_interpreter.clear_queue()
	var too_deep: bool = depth_interpreter.enqueue("$x = (((((((((((((((((((((1))))))))))))))))))))))")
	t.ok(not too_deep)
	var deep_result: GASResult = depth_interpreter.flush()
	t.ok(not deep_result.ok)
	if deep_result.first_error() != null:
		t.ok(deep_result.first_error().code == GASError.Code.PARSE)


func _deep_snapshots(t) -> void:
	t.test("symbol_table snapshots are deep copies")
	var interpreter: GASInterpreter = H.bare_interpreter()
	interpreter.enqueue("$arr = [1, 2]")
	var result: GASResult = interpreter.flush()
	t.ok(result.ok)
	var snapshot: Array = result.symbol_table.get("arr")
	snapshot.append(3.0)
	t.eq(result.symbol_table.get("arr"), [1.0, 2.0, 3.0])
	var next_result: GASResult = interpreter.flush()
	t.eq(next_result.symbol_table.get("arr"), [1.0, 2.0], "mutating a returned snapshot must not mutate interpreter state")
	t.eq(interpreter.get_variable("arr"), [1.0, 2.0])


func _comment_only_blocks(t) -> void:
	t.test("comment-only priority blocks are ignored")
	var interpreter: GASInterpreter = H.bare_interpreter()
	var queued: bool = interpreter.enqueue_blocks("[10]\n$b = 2\n[20]\n# placeholder block\n\n")
	t.ok(queued)
	var result: GASResult = interpreter.flush()
	t.ok(result.ok, result.first_error().to_string() if not result.ok else "")
	t.eq(result.symbol_table.get("b", null), 2.0)

	var comment_file: GASInterpreter = H.bare_interpreter()
	var path: String = "user://gas_tests/comment_only.gas"
	H.write_text(path, "[10]\n# nothing here\n")
	t.ok(comment_file.enqueue_file(path))
	var file_result: GASResult = comment_file.flush()
	t.ok(file_result.ok, "a comment-only file should be a valid no-op")
	t.eq(file_result.value, null)


func _error_to_string(t) -> void:
	t.test("GASError formatting")
	var config: GASInterpreterConfig = H.bare_config()
	config.missing_symbol_is_error = true
	var interpreter: GASInterpreter = GASInterpreter.create(config)
	interpreter.enqueue("$x = $nope")
	var result: GASResult = interpreter.flush()
	t.ok(not result.ok)
	var error: GASError = result.first_error()
	t.ok(error.to_string().begins_with("GASError(EVALUATION: "))
	t.ok(error.to_string().contains("at 1:"), error.to_string())
