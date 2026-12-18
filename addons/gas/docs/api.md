# GAS API Reference

All classes are registered by the `gas` GDExtension library. They are available in GDScript, C#, and any other Godot scripting language once the extension is loaded.

> **Constructor note:** GDExtension classes are created with no arguments (`.new()`) and do not accept GDScript-style constructor arguments. GAS provides explicit static factories for objects that need configuration: `GASInterpreter.create(config)`, `Entity.create(...)`, and `BattleContext.create(...)`.

## `GASInterpreterConfig`

Configuration for one interpreter. The config is frozen when passed to `GASInterpreter.create()`; later top-level assignments are rejected and leave the old value in place. Getter arrays are copies, so mutating them after creation has no effect.

| Property | Type | Default | Meaning |
|---|---|---|---|
| `function_mode` | `FunctionMode` | `REGISTRY_AND_LIBRARY` | Which function sources may be called. |
| `auto_load_libraries` | `bool` | `true` | Load `library_paths` during `GASInterpreter.create()`. |
| `library_paths` | `Array` of `String` | `[]` | Directories scanned for `.gd` function libraries. |
| `library_search_recursive` | `bool` | `true` | Recurse into subdirectories when scanning libraries. |
| `library_conflict` | `LibraryConflict` | `REGISTRY_WINS` | How explicit/library name conflicts are resolved. |
| `enable_external_fallback` | `bool` | `false` | Call `external_call_handler` for unresolved function names. |
| `external_call_handler` | `Callable` | empty | Signature `(name: String, args: Array) -> Variant`. |
| `default_missing_symbol` | any | `0` | Value returned for an undefined variable. |
| `missing_symbol_is_error` | `bool` | `false` | Make undefined variables an `EVALUATION` error instead. |
| `ast_cache_limit` | `int` | `256` | Parsed-program cache capacity (0 disables). |
| `file_cache_limit` | `int` | `64` | File cache capacity (0 disables). |
| `rng` | `RandomNumberGenerator` | new RNG | Shared RNG for dice and libraries with an `rng` property. |
| `profiler` | `GASProfiler` | `null` | Optional live profiler. |
| `max_expression_depth` | `int` | `256` | Parse recursion/AST depth limit (1-4096). |
| `max_dice_count` | `int` | `1000` | Total dice allowed per evaluation. |
| `frozen` | `bool` (read-only) | `false` | Whether the config has been frozen. |

### `FunctionMode` constants

- `NONE`: no registered or library functions resolve. The external fallback (if enabled) still applies.
- `REGISTRY_ONLY`: only functions added through `register_function(s)`.
- `LIBRARY_ONLY`: only functions loaded from `library_paths`.
- `REGISTRY_AND_LIBRARY`: explicit registrations first, then libraries.

### `LibraryConflict` constants

- `REGISTRY_WINS`: skip the library entry; no conflict warning.
- `REPORT_CONFLICT`: skip the library entry and add a warning.
- `LIBRARY_WINS`: remove the explicit registration and use the library entry. This matches v1's destructive behavior; it can make an explicit registration disappear across a reload.

Function modes and conflict handling are snapshotted at interpreter creation; changing the config object afterward is rejected because the config is frozen.

## `GASInterpreter`

### Creation

```gdscript
var interpreter := GASInterpreter.new()              # default configuration
var configured := GASInterpreter.create(config)      # frozen config snapshot
```

`GASInterpreter.new()` uses `GASInterpreterConfig` defaults. Unlike v1, the default configuration is valid without any library path: library mode with an empty `library_paths` list is a no-op.

### Enqueue and flush

| Method | Description |
|---|---|
| `enqueue(source: String, priority: int = 0) -> bool` | Parse now; enqueue one expression. Fails closed on lexical/syntax errors. |
| `enqueue_blocks(source: String, base_priority: int = 0) -> bool` | Split line-anchored priority blocks and enqueue them. Atomic: if any block fails to parse, nothing is enqueued. Returns `true` when there is nothing to enqueue (blank/comment-only). |
| `enqueue_file(path: String, base_priority: int = 0) -> bool` | Load/split/parse a `.gas` file (cached) and enqueue its blocks. Atomic. |
| `flush() -> GASResult` | Evaluate all queued expressions in priority order and return one result. Drains the queue. |

Parse failures from `enqueue*` are recorded and returned by the next `flush()`. `flush()` also works when no work is queued: it returns `ok = true`, `value = null` if no pending errors exist. If any error (pending or evaluation) occurs, `ok` is `false` and `value` is `null`.

Lower priorities run first; equal priorities run in enqueue order. `base_priority` is added to every block marker's priority.

### Variables

| Method | Description |
|---|---|
| `set_variable(name: String, value: Variant) -> void` | Set a variable. |
| `get_variable(name: String) -> Variant` | Get a variable. Missing names return `default_missing_symbol`, or `null` if `missing_symbol_is_error` is enabled. |
| `has_variable(name: String) -> bool` | Check existence. |
| `clear_variables() -> void` | Remove all variables. |
| `get_symbol_count() -> int` | Number of stored variables. |

### Functions

| Method | Description |
|---|---|
| `register_function(name: String, callable: Callable) -> void` | Add/replace an explicit function. |
| `register_functions(entries: Dictionary) -> void` | Add/replace explicit functions from a `String -> Callable` dictionary. Invalid entries are rejected with engine errors. |
| `clear_functions() -> void` | Remove explicit functions only. Library functions remain. |
| `has_function(name: String) -> bool` | Whether the name resolves under the current function mode. |
| `reload_libraries() -> GASResult` | Rescan configured library directories. Returns errors/warnings; does not touch the queue. |
| `get_init_result() -> GASResult` | Result of construction/auto-library loading, including warnings. |

Explicit and library callables must be valid. Callable arity and simple argument-type checks are applied before invocation when Godot provides method metadata; that metadata is captured once when the callable is registered or loaded, so call-time checks are O(number of arguments) rather than a method-list scan. Otherwise the callback is trusted. A GDScript runtime error inside a callback cannot be intercepted by a GDExtension.

### Signals and utilities

- `evaluation_failed(result: GASResult)` is emitted whenever `flush()` returns a result with `ok == false`.
- `get_profiler() -> GASProfiler` returns the configured profiler (or `null`).
- `clear_cache() -> void` clears both AST and file caches; sizes are reported on the next flush.

### Cache behavior

- The AST cache is keyed by exact source text and uses LRU eviction.
- The file cache is keyed by path and **content hash**, not just modification time. A rewritten file is always reloaded even if its timestamp is unchanged.
- File parsing stores block ASTs in the file cache, so repeated `enqueue_file` calls avoid reparsing.
- `library_paths` scans are sorted for deterministic library ordering.

### Error workflow example

```gdscript
var ok := interpreter.enqueue("$damage = (1 + 2")   # false
var result := interpreter.flush()                    # ok == false
var error: GASError = result.first_error()
print(error.code, error.message, error.line, error.column)

interpreter.enqueue("$x = 1 / 0")
result = interpreter.flush()                         # ok == false, value == null
# a queue may still be reused for later calls
```

## `GASError`

| Property | Type | Meaning |
|---|---|---|
| `code` | `GASError.Code` | Error category. |
| `message` | `String` | Human-readable description. |
| `line`, `column` | `int` | 1-based source position; 0 when not applicable (I/O errors). |
| `source` | `String` | Exact source/block text that failed, when available. |
| `file` | `String` | File path for file-loaded blocks, otherwise empty. |

`GASError.Code` constants: `LEXICAL`, `PARSE`, `EVALUATION`, `IO`, `FUNCTION_NOT_FOUND`, `DIVISION_BY_ZERO`, `INVALID_ARGUMENT`.

`to_string() -> String` (inherited from `Object`, backed by the addon's `_to_string()` override) formats the error as `GASError(CODE: message at line:column [file])`.

## `GASResult`

| Property | Type | Meaning |
|---|---|---|
| `ok` | `bool` | True when there are no parse/evaluation errors. |
| `value` | any | Value of the last successfully evaluated queued expression; `null` when `ok` is `false`. |
| `errors` | `Array` of `GASError` | All pending and evaluation errors collected by the flush. |
| `warnings` | `Array` of `GASError` | Non-fatal warnings. |
| `symbol_table` | `Dictionary` | Deep-copied snapshot of variables after flush. |

Methods: `first_error() -> GASError`, `first_warning() -> GASError` (return `null` when there are none).

Mutating arrays/dictionaries inside `symbol_table` does not affect interpreter state.

## `GASProfiler` and `GASProfilerSnapshot`

`GASProfiler` exposes live cumulative counters, a `reset()` method, and `snapshot() -> GASProfilerSnapshot`. A snapshot is an immutable copy.

Both classes expose these read-only properties:

`ast_cache_hits`, `ast_cache_misses`, `file_cache_hits`, `file_cache_misses`, `parse_count`, `parse_usec`, `evaluate_count`, `evaluate_usec`, `enqueue_count`, `enqueue_usec`, `flush_count`, `flush_usec`, `error_count`, `warning_count`, `max_queue_depth`, `symbol_count`, `ast_cache_size`, `file_cache_size`.

`parse_count` counts parse requests (cache hits and misses), and `evaluate_count` counts queued-expression evaluations. Timings use monotonic microseconds. `*_usec` measurements overlap by design (parse is included in enqueue; evaluation is included in flush).

## Battle layer

### `Entity`

Battle participant. Fields can be set via factory or properties.

```gdscript
var goblin := Entity.create("goblin", {"strength": 14.0}, ["[10] $damage = $strength + 2d6"])
```

| Member | Meaning |
|---|---|
| `entity_name: String` | Display name. |
| `stats: Dictionary` | Stat values. |
| `statements: Array` | GAS statement strings. |
| `has_stat(key: String) -> bool` | Stat existence. |
| `get_stat(key: String, default_value = 0) -> Variant` | Stat lookup. |

### `BattleConfiguration` (Resource)

| Property | Type | Meaning |
|---|---|---|
| `calculator_path` | `String` | `.gas` file enqueued after entity statements; empty skips it. |
| `attacker_stats` | `Dictionary` | `entity stat key -> GAS variable name` for the attacker. |
| `defender_stats` | `Dictionary` | Same mapping for the defender. |
| `functions` | `Dictionary` | `function name -> BattleConfiguration.Role` (ATTACKER or DEFENDER). Each generates a one-argument stat accessor function. |
| `calculator_base_priority` | `int` | Priority offset for the calculator file. |
| `statement_base_priority` | `int` | Priority offset for entity statements. |

### `BattleContext`

```gdscript
var context := BattleContext.create(attacker, defender, battle_config, interpreter)
var result: BattleResult = context.run()
```

`run()`:

1. Clears variables, queued expressions/pending errors, and explicit functions on the interpreter.
2. Seeds attacker and defender stat variables according to the configuration mappings.
3. Registers one role function per configured `functions` entry. The generated function takes one stat-key string.
4. Enqueues entity statements (attacker then defender), then the calculator file. This preserves the documented pipeline order for equal priorities.
5. Flushes and returns a `BattleResult`.

Configurations that are incomplete (missing attacker/defender/configuration/interpreter) return a failed `BattleResult` with `INVALID_ARGUMENT`. Malformed statements or a malformed calculator make the battle result fail rather than silently dropping code. Role functions remain registered after `run()`.

### `BattleResult`

| Member | Meaning |
|---|---|
| `gas_result: GASResult` | Underlying result (property). |
| `get_ok() -> bool` | True when wrapping a successful result. |
| `get_symbols() -> Dictionary` | Symbol table, or `{}` when no result exists. |
| `get_errors() -> Array` | Errors, or `[]` when no result exists. |
| `get_warnings() -> Array` | Warnings, or `[]` when no result exists. |

## Function library contract

A library is a GDScript file extending `RefCounted`:

```gdscript
extends RefCounted

var metadata: Dictionary[String, Callable] = {
    "my_fn": _my_fn,
}

var rng: RandomNumberGenerator

func _my_fn(value: float) -> float:
    return value * 2.0
```

- Keys in `metadata` are function names; values must be valid Callables.
- Missing/invalid metadata produces `INVALID_ARGUMENT`/`IO` errors and initialization or reload fails.
- If the script has an `rng` property, the interpreter's RNG is assigned before functions are used.
- Directory entries, including nested directories, are visited in sorted order. Both `.gd` files and exported `.gd.remap` entries are discovered.
- Duplicate names across libraries: the first entry is kept and a warning is recorded.
- `reload_libraries()` re-reads and re-instantiates library scripts from disk (using fresh resource loads), so edited library files take effect without restarting.
- Invalid directories/files are reported in the returned `GASResult` (or `get_init_result()` during construction).

## Threading

Interpreters, caches, profiler state, and the battle wrapper are not synchronized. Use one interpreter per thread and do not mutate the same instance concurrently.
