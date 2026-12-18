extends SceneTree

const H = preload("res://tests/test_helpers.gd")
const SUITES: Array = [
	preload("res://tests/test_core.gd"),
	preload("res://tests/test_regressions.gd"),
	preload("res://tests/test_files_libraries.gd"),
	preload("res://tests/test_battle_profiler.gd"),
]

var _checks: int = 0
var _failures: Array[String] = []
var _suite_name: String = ""
var _test_name: String = ""
var _suite_checks_start: int = 0
var _started_usec: int = 0
var _verbose: bool = false


func _initialize() -> void:
	_started_usec = Time.get_ticks_usec()
	print("GAS test suite (engine %s)" % Engine.get_version_info().get("string", "unknown"))

	var requested_suite: String = ""
	for argument: String in OS.get_cmdline_user_args():
		if argument.begins_with("--suite="):
			requested_suite = argument.substr("--suite=".length())
		elif argument == "--verbose":
			_verbose = true

	for suite_script: GDScript in SUITES:
		var suite = suite_script.new()
		if not requested_suite.is_empty() and suite.SUITE_NAME != requested_suite:
			continue
		_suite_name = suite.SUITE_NAME
		_suite_checks_start = _checks
		_test_name = "<setup>"
		var failures_before: int = _failures.size()
		print("  SUITE %s" % _suite_name)
		suite.run(self)
		var suite_checks: int = _checks - _suite_checks_start
		var suite_failures: int = _failures.size() - failures_before
		if suite_failures == 0:
			print("    ok (%d checks)" % suite_checks)
		else:
			print("    FAILED (%d checks, %d failures)" % [suite_checks, suite_failures])

	H.clean_temp()
	var elapsed_ms: float = float(Time.get_ticks_usec() - _started_usec) / 1000.0
	if _failures.is_empty():
		print("ALL TESTS PASSED: %d checks in %.1f ms" % [_checks, elapsed_ms])
		quit(0)
	else:
		print("TESTS FAILED: %d checks, %d failures in %.1f ms" % [_checks, _failures.size(), elapsed_ms])
		for failure: String in _failures:
			print("  - " + failure)
		quit(1)


func test(name: String) -> void:
	_test_name = name
	if _verbose:
		print("    test: " + name)


func ok(condition: bool, label: String = "") -> void:
	_checks += 1
	if not condition:
		_fail("expected a true condition" + _label_suffix(label))


func eq(actual: Variant, expected: Variant, label: String = "") -> void:
	_checks += 1
	if not _values_equal(actual, expected):
		_fail("got %s, expected %s%s" % [str(actual), str(expected), _label_suffix(label)])


func approx(actual: Variant, expected: float, tolerance: float = 0.000001, label: String = "") -> void:
	_checks += 1
	if typeof(actual) != TYPE_INT and typeof(actual) != TYPE_FLOAT:
		_fail("got non-numeric %s, expected approximately %s%s" % [str(actual), str(expected), _label_suffix(label)])
		return
	if abs(float(actual) - expected) > tolerance:
		_fail("got %s, expected approximately %s%s" % [str(actual), str(expected), _label_suffix(label)])


func is_nullish(value: Variant, label: String = "") -> void:
	_checks += 1
	if value != null:
		_fail("got %s, expected null%s" % [str(value), _label_suffix(label)])


func fail(message: String) -> void:
	_checks += 1
	_fail(message)


func _label_suffix(label: String) -> String:
	return "" if label.is_empty() else " (%s)" % label


func _fail(message: String) -> void:
	_failures.append("[%s / %s] %s" % [_suite_name, _test_name, message])


func _values_equal(actual: Variant, expected: Variant) -> bool:
	if (typeof(actual) == TYPE_INT or typeof(actual) == TYPE_FLOAT) and (typeof(expected) == TYPE_INT or typeof(expected) == TYPE_FLOAT):
		return is_equal_approx(float(actual), float(expected))
	return actual == expected
