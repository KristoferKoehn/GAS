# GAS addon

GAS is a native Godot GDExtension formula engine: priority blocks, dice, function libraries, batch evaluation, caching, profiling, and the battle wrapper. This folder is the complete drop-in runtime.

## Install

Copy this folder to `addons/gas/` in your Godot project, so that you have:

```text
your_project/
  addons/
    gas/
      gas.gdextension
      bin/
      function_libraries/
      ...
```

If you are installing from the packaged ZIP, extract it at your project root; it already contains the `addons/gas/` prefix.

No editor-plugin enable step is required. Godot loads the `.gdextension` automatically when it scans the project; open the project (or reimport if it was already open) to make the native classes available.

### Requirements and platforms

- Godot **4.8 or newer** (developed and verified with Godot 4.8-stable).
The packaged addon includes single-precision debug and release libraries for:

- Windows x86_64
- Linux x86_64
- macOS universal (x86_64 + arm64)
- Android: `arm64`, `arm32`, `x86_64`, and `x86_32`
- Web: `wasm32`, with both threaded and non-threaded variants

The manifest lists every target; Godot loads the binary matching the current platform and build. These binaries target standard **single-precision** Godot builds. iOS is not included.

For Web exports, enable **Extensions Support** in the Web export preset (and cross-origin isolation as required by Godot). For Android, enable the ABI(s) you ship in the Android export preset.

## Quick start

```gdscript
var config: GASInterpreterConfig = GASInterpreterConfig.new()
config.function_mode = GASInterpreterConfig.FunctionMode.REGISTRY_AND_LIBRARY
config.library_paths = ["res://addons/gas/function_libraries"]
config.rng.seed = 7

# GDExtension classes cannot take constructor arguments.
var interpreter: GASInterpreter = GASInterpreter.create(config)

interpreter.set_variable("strength", 14.0)
interpreter.enqueue("$damage = $strength + 2d6")
var result: GASResult = interpreter.flush()
print(result.value)
print(result.symbol_table)
```

`GASInterpreter.new()` creates an interpreter with the default configuration and no libraries. `Entity.new()`, `BattleConfiguration.new()`, `BattleResult.new()`, and `BattleContext.new()` also work with default construction; use `Entity.create(...)`, `BattleContext.create(...)`, and `GASInterpreter.create(config)` for their configured forms.

GAS v1 code is not source-compatible with this package: remove an existing `GASCore/` folder to avoid global class-name collisions, and use the `.create(...)` factories above.

## Functions bundled with the addon

The three example libraries in `function_libraries/` are:

- math: `floor`, `ceil`, `abs`, `max`, `min`, `clamp`
- dice: `roll`, `d20`, `d6`, `advantage`, `disadvantage`
- arrays: `sum`, `average`, `count`

Point `config.library_paths` at that folder (as shown above) or at your own library folder. The example `.gas` formulas are in `gas_scripts/`.

## Documentation

- [Language reference](docs/language.md)
- [API reference](docs/api.md)

## Exporting a project that uses GAS files

GDScript function libraries in the addon are handled by the loader, including `.gd.remap` files in exported projects. Files loaded with `enqueue_file()` are read through `FileAccess` as plain `.gas` files: if your game loads `.gas` files from `res://`, add `*.gas` to the export preset's non-resource include filter so they are packed.

## License

0BSD. See `LICENSE`.
