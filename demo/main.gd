extends Control

@onready var label: Label = $Label


func _ready() -> void:
	var config: GASInterpreterConfig = GASInterpreterConfig.new()
	config.function_mode = GASInterpreterConfig.FunctionMode.REGISTRY_AND_LIBRARY
	config.library_paths = ["res://addons/gas/function_libraries"]
	config.rng.seed = 7

	var interpreter: GASInterpreter = GASInterpreter.create(config)
	var init_result: GASResult = interpreter.get_init_result()
	if not init_result.ok:
		_show_error("GAS\nInitialization error: %s" % _format_errors(init_result.errors))
		return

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
	var battle_result: BattleResult = context.run()

	if battle_result.get_ok():
		var summary: String = "GAS demo\nFinal damage: %s\n\n%s" % [
			str(battle_result.get_symbols().get("final_damage", 0)),
			_format_symbols(battle_result.get_symbols()),
		]
		_show_error(summary)
		print(summary)
	else:
		_show_error("GAS\nBattle error: %s" % _format_errors(battle_result.get_errors()))


func _show_error(text: String) -> void:
	label.text = text
	if not text.begins_with("GAS demo"):
		push_error(text)


func _format_errors(errors: Array) -> String:
	var parts: PackedStringArray = PackedStringArray()
	for error: GASError in errors:
		parts.append(error.to_string())
	return "; ".join(parts)


func _format_symbols(symbols: Dictionary) -> String:
	var keys: Array = symbols.keys()
	keys.sort()
	var lines: PackedStringArray = PackedStringArray()
	for key in keys:
		lines.append("%s = %s" % [key, str(symbols[key])])
	return "\n".join(lines)
