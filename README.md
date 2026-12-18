# GAS

**GAS** is a native Godot GDExtension that carries forward the GAS formula engine: ordered priority blocks, dice, function libraries, batch evaluation, caching, profiling, and the battle wrapper. The core lexer, parser, evaluator, caches, and function-library loader are implemented in C++ with [godot-cpp](https://github.com/godotengine/godot-cpp).

This is the native rewrite of the original GDScript GAS engine, not a verbatim port. The original behavior and API surface are retained where they make sense, and the correctness and documentation problems found in the original review are fixed explicitly. A migration summary is below.

## Install as a drop-in addon

The runtime is self-contained in [addons/gas](addons/gas/). Copy that folder into another Godot project's `addons/` folder, or extract the package produced by `package_addon.py` at the project root. No plugin enable step or build is required for users. See the [addon README](addons/gas/README.md) for the consumer quick start.

The packaged addon includes single-precision debug and release binaries for **Windows x86_64**, **Linux x86_64**, **macOS universal** (x86_64 + arm64), **Android** (`arm64`, `arm32`, `x86_64`, `x86_32`), and **Web** (`wasm32`, threaded and non-threaded). [gas.gdextension](addons/gas/gas.gdextension) declares all of them, and Godot selects the matching build at runtime. iOS is not included.

The binary matrix is built by the [GitHub Actions build workflow](.github/workflows/build-release.yml).

## Requirements

- Standard **single-precision** Godot **4.8 or newer** (developed and verified with Godot 4.8-stable).
- Building from source additionally requires Python 3.8+ and SCons, plus a C++17 compiler.
- A matching `godot-cpp` checkout in `thirdparty/godot-cpp` (`10.0.1-stable`, targeting GDExtension API 4.8, was used here).

The `thirdparty/godot-cpp` directory is intentionally ignored by Git. To recreate a checkout:

```powershell
New-Item -ItemType Directory -Force thirdparty | Out-Null
git clone --depth 1 --branch 10.0.1-stable https://github.com/godotengine/godot-cpp.git thirdparty/godot-cpp
```

The extension build passes `api_version=4.8` to `godot-cpp` from [SConstruct](SConstruct).

## Build

Windows with MinGW (the configuration used for this workspace):

```powershell
scons platform=windows use_mingw=yes target=template_debug arch=x86_64 -j8
```

Release build:

```powershell
scons platform=windows use_mingw=yes target=template_release arch=x86_64 -j8
```

Other targets use the matching `platform=` value and omit `use_mingw=yes`:
- Linux x86_64: `scons platform=linux arch=x86_64 target=template_release -j8`
- macOS universal: `scons platform=macos arch=universal target=template_release -j8`
- Android: set `ANDROID_NDK_ROOT` (NDK r28b / 28.1.13356709) and run `scons platform=android arch=<arm64|arm32|x86_64|x86_32> target=template_release -j8`
- Web: with Emscripten 4.0.11 active, run `scons platform=web arch=wasm32 target=template_release -j8` (threads) or add `threads=no` for the single-threaded build

The `.github/workflows/build-release.yml` workflow builds the complete matrix on GitHub runners and uploads the resulting binaries as workflow artifacts.

The build produces the runtime binary inside `addons/gas/bin/`. Godot resolves it through `addons/gas/gas.gdextension`. Use the matching debug/release build for each platform.

Both the debug and release libraries in this workspace were built and verified on Godot 4.8-stable with the 645-check suite and the demo scene. Use the release output when exporting.

## Run the demo and tests

```powershell
# Build the import/class cache once after building the extension.
godot --headless --path . --import

# Foreground demo scene (or open the project in the editor).
godot --path .

# Headless regression suite.
godot --headless --path . -s res://tests/test_runner.gd

# Optional: one suite and verbose test names while debugging.
godot --headless --path . -s res://tests/test_runner.gd -- --suite=core --verbose
```

The test command exits with code `0` only when every check passes. The suite currently contains 645 checks covering the original behavior, regression cases, files/libraries, the battle layer, and the profiler.

> **Known Godot issue:** on some Godot versions, the first cold `--headless --import` of a project containing **any** GDExtension can crash at process exit even though the import finishes. The crash is engine-side and not specific to GAS; running the import command again exits cleanly. See [godotengine/godot#125063](https://github.com/godotengine/godot/issues/125063).

To produce a drop-in ZIP whose root contains `addons/gas/`, run:

```powershell
python package_addon.py
```

The archive is written to `dist/gas-addon.zip`. The packaging script verifies that every library declared in `gas.gdextension` exists inside the addon.

To build the release bundle set (combined and per-platform addon ZIPs plus checksums), run `python package_release.py` after all target binaries are present. Its output goes to `dist/release-assets/`.

## Quick start

```gdscript
var config: GASInterpreterConfig = GASInterpreterConfig.new()
config.function_mode = GASInterpreterConfig.FunctionMode.REGISTRY_AND_LIBRARY
config.library_paths = ["res://addons/gas/function_libraries"]
config.rng.seed = 7

# GDExtension classes do not support GDScript-style constructor arguments,
# so configured interpreters are created with this factory method.
var interpreter: GASInterpreter = GASInterpreter.create(config)

interpreter.set_variable("strength", 14.0)
interpreter.enqueue("$damage = $strength + 2d6")
var result: GASResult = interpreter.flush()
print(result.value)
print(result.symbol_table)
```

`GASInterpreter.new()` creates an interpreter with the default configuration. That works out of the box now: the default library mode with an empty `library_paths` is a harmless no-op.

## GDExtension constructor note

Native extension classes are instantiated without arguments in GDScript. GAS keeps the original class and method names and adds factory methods:

| Original GDScript GAS | Native GAS |
|---|---|
| `GASInterpreter.new(config)` | `GASInterpreter.create(config)` |
| `Entity.new(name, stats, statements)` | `Entity.create(name, stats, statements)` |
| `BattleContext.new(attacker, defender, config, interpreter)` | `BattleContext.create(attacker, defender, config, interpreter)` |

`GASInterpreter.new()`, `Entity.new()`, `BattleConfiguration.new()`, `BattleResult.new()`, and `BattleContext.new()` (then assigning properties) also work. Configuration is frozen as soon as it is passed to `GASInterpreter.create()`.

## Public classes

| Class | Purpose |
|---|---|
| `GASInterpreter` | Facade: enqueue/parse, flush/evaluate, variables, functions, caches, result signal |
| `GASInterpreterConfig` | Function modes, library paths/conflict policy, fallback, missing-symbol behavior, cache sizes, RNG, profiler, limits |
| `GASResult` | `ok`, `value`, `errors`, `warnings`, `symbol_table`, plus `first_error()` / `first_warning()` |
| `GASError` | Code, message, line, column, source text, file path, and `to_string()` |
| `GASProfiler` / `GASProfilerSnapshot` | Live timing/cache/error counters and immutable snapshots |
| `Entity` | Battle participant: name, stats, `[priority]` statement strings |
| `BattleConfiguration` | Resource describing stat mappings, role functions, calculator file, and priority offsets |
| `BattleContext` | Seeds variables, registers role functions, enqueues statements/calculator, flushes |
| `BattleResult` | Domain wrapper for a `GASResult` (`get_ok`, `get_symbols`, `get_errors`, `get_warnings`) |

The complete class reference is in [docs/api.md](addons/gas/docs/api.md); the language reference is in [docs/language.md](addons/gas/docs/language.md).

## What changed from the original GDScript version

### Correctness and robustness

- **Parsing fails closed.** `enqueue`, `enqueue_blocks`, and `enqueue_file` reject any source with lexical or syntax errors. They never queue a partially parsed AST. Errors are returned by the next `flush()`, matching the original pending-error workflow.
- **Runtime type errors are captured.** Operators and comparisons are type-checked in native code before evaluation. A bad operation produces a `GASError` instead of letting a Godot GDScript runtime error escape. `flush().value` is `null` whenever the result is not `ok`.
- **Every error is located.** Parse and evaluation errors carry line/column coordinates and the source string that produced them. File-based errors also carry the file path.
- **Newlines separate statements.** A newline terminates a statement except inside `(...)`, `[...]`, argument lists, or after an operator/`=`. The v1 behavior (`$a = 10` followed by `-2` silently becoming `$a = 10 - 2`) is gone.
- **Boolean precedence and short-circuiting are conventional.** `and` binds tighter than `or`, `not` is looser than equality/comparison and tighter than `and`, and `and`/`or` do not evaluate an unnecessary right operand.
- **Power and unary precedence are standard.** `-2 ^ 2` is `-(2 ^ 2)` and `^` is right-associative.
- **Numeric behavior is explicit.** All arithmetic is performed in double precision. `/` is always floating-point division (no integer-division trap), `%` uses floating remainder, and non-finite results are rejected. Library functions may still return ints; numeric comparison is value-based across int and float.
- **Priority blocks are line-aware.** A marker is recognized only at the start of a line (after optional spaces/tabs), so `[N]` in comments or string literals no longer splits blocks. Text before the first marker becomes a priority-0 prelude instead of being dropped. Comment-only and empty blocks are ignored. Same-line content such as `[10] $x = 1` is still supported.
- **Enqueue operations are atomic.** If any block in `enqueue_blocks` or `enqueue_file` fails to parse, nothing from that call is queued.
- **File-cache invalidation uses a content hash.** Rapid edits that keep the same one-second modification timestamp can no longer return stale `.gas` blocks.
- **Library diagnostics are complete and deterministic.** Files are scanned in sorted order, duplicate library names produce warnings and keep the first definition, `REGISTRY_WINS` is quiet, `REPORT_CONFLICT` warns, and initial library warnings are no longer lost. Library scanning is fresh-load on reload, so edited library scripts take effect.
- **Library calls are validated before invocation when method metadata is available.** Wrong arity and obvious type mismatches produce `INVALID_ARGUMENT` instead of silently returning `null`/zero. Validation metadata is captured once at registration/load time, so repeated calls do not rescan Godot method lists. (See limitations below for callables.)
- **Resource limits.** `max_expression_depth` bounds parser/AST depth and `max_dice_count` bounds the total number of dice rolled by one evaluation.
- **Snapshots are deep-copied.** Mutating `result.symbol_table` arrays or dictionaries cannot mutate interpreter variables.
- **The default configuration is usable.** `GASInterpreter.new()` no longer fails because library mode is active with no library path.
- **Battle ordering and failure behavior are fixed.** The calculator is enqueued after entity statements (matching the documented pipeline order), malformed statements fail the battle, role functions remain valid after the run, and the demo seeds the RNG.

### Preserved API and behavior

- Class names and most methods match v1: enqueue/flush workflow, `set_variable`, variable queries, function registration, library reload, profiler, caches, evaluation-failed signal, battle result accessors, priority ordering, seeded dice, library `metadata`/`rng` injection.
- `GASInterpreterConfig.function_mode` has `NONE`, `REGISTRY_ONLY`, `LIBRARY_ONLY`, `REGISTRY_AND_LIBRARY`.
- `library_conflict` has `REGISTRY_WINS`, `LIBRARY_WINS`, `REPORT_CONFLICT`.
- `clear_functions()` clears explicit functions only; library functions remain until `reload_libraries()`.
- Priorities run low to high and equal priorities preserve enqueue order.
- Example `.gas` scripts and the three GDScript function libraries were carried over.

### Additive changes

- `GASInterpreterConfig.max_expression_depth` (default 256) and `max_dice_count` (default 1000).
- `GASError.file` (source path context for file-based errors) and `GASError.to_string()`.
- `GASInterpreterConfig.frozen` read-only property.
- `GASResult.first_warning()`, `BattleResult` property `gas_result`.
- A public `GASInterpreter.create(config)` factory and factory methods for `Entity` and `BattleContext`.
- Multiple statements separated by empty statements (`;;`) are accepted and ignored.
- Strings accept `\n`, `\r`, `\t`, `\\`, and `\"` escapes. Numbers accept `.5`, `1.`, and exponent notation.

### Intentional behavior changes

- Numeric literals, arithmetic, and dice results are doubles. (v1 mixed floats and ints; `5 / 2` was already 2.5 for literals, but int-returning functions could trigger integer division.)
- Logical `and`/`or` return booleans using truthiness; equality across unrelated types is `false` instead of erroring.
- `result.value` is `null` when `result.ok` is `false`, rather than the value of the last successful expression.
- File load failures and malformed blocks surface on the following `flush()`, as before, but they are now guaranteed to be present.
- `LIBRARY_WINS` still removes an explicitly registered function when a library entry conflicts, matching v1; use `REGISTRY_WINS` or `REPORT_CONFLICT` for non-destructive policies.

## Function libraries

A library is a `.gd` file extending `RefCounted` with a `metadata` dictionary of Callables:

```gdscript
extends RefCounted

var metadata: Dictionary[String, Callable] = {
    "triple": _triple,
}

var rng: RandomNumberGenerator # optional; injected by the interpreter

func _triple(value: float) -> float:
    return value * 3.0
```

Point `config.library_paths` at a directory. Scanning is recursive by default. Files are visited in sorted order for deterministic conflict handling. If a library declares an `rng` property, the interpreter's configured RNG is injected so library dice share deterministic state with GAS `2d6` expressions.

The bundled examples are in [function_libraries/](addons/gas/function_libraries/): scalar math (`floor`, `ceil`, `abs`, `max`, `min`, `clamp`), dice (`roll`, `d20`, `d6`, `advantage`, `disadvantage`), and arrays (`sum`, `average`, `count`).

## Limitations

- User-provided Callables and external handlers are **trusted code**. GAS validates their argument count and types before calling only when Godot exposes method metadata for the callable. A GDScript runtime error inside a callback cannot be caught by a GDExtension and is not converted into a `GASError`.
- GAS remains an expression language: no user-defined functions, loops, indexing, dictionaries, or control flow inside `.gas` files. GDScript callables provide those capabilities.
- Interpreter state, caches, and profiler counters are single-threaded; do not share one interpreter across threads.
- Priority markers use unsigned integers. Negative priorities are only possible through `base_priority` offsets.
- Hot-reloading the C++ library itself is controlled by Godot (`reloadable = true`); the in-memory interpreter and caches are not automatically rebuilt when a new DLL is deployed.

## Project layout

```
GAS/
  addons/gas/           self-contained drop-in runtime (copy this folder)
    gas.gdextension     extension metadata
    bin/                  built extension libraries
    function_libraries/   example GDScript function libraries
    gas_scripts/          example .gas formulas
    docs/                 language and API reference
    README.md             consumer install/quick-start guide
    LICENSE
  project.godot           development project, demo main scene
  SConstruct              native build (outputs into addons/gas/bin/)
  package_addon.py        builds the combined dist/gas-addon.zip
  package_release.py      builds dist/release-assets/ (combined + per-platform ZIPs)
  .github/workflows/      native-runner release binary builds
  src/                    C++ sources
    api/                  GDExtension-facing classes
    core/                 lexer, parser, AST, evaluator, engine
  demo/                   runnable headless/UI battle demo
  tests/                  GDScript regression suite
```

## License

GAS is released under the 0BSD license. See [LICENSE](LICENSE).
